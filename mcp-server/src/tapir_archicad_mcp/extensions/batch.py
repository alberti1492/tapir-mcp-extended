"""Prevalidated ordered plans reduce tool round trips; they are not atomic."""
from typing import Any
from pydantic import BaseModel, ConfigDict, Field, PrivateAttr, model_validator
from tapir_archicad_mcp.tools.tool_registry import (
    TOOL_CALLABLE_REGISTRY, TOOL_DISCOVERY_CATALOG, get_tool_entry, register_tool_for_dispatch,
)

BATCH_KEY = "workflow_execute_batch"
EXCLUDED_TITLES = {
    "QuitArchicad", "NewProject", "OpenProject", "CloseProject", "OpenFile",
    "SendChanges", "ReceiveChanges", "SendAndReceiveChanges", "SendAndReceive",
    "ResetLibraries", "UploadLibrariesToBIMcloud", "RemoveLibrariesFromBIMcloud",
    "GetPointFromUser", "GetLineFromUser", "GetArcFromUser", "GetPolygonFromUser", "GetElementFromUser",
    "ShowDialog", "OpenSettingsDialog", "ShowIFCExportSettings", "UpdateZones",
    "RunPythonScript", "ExecuteScript", "RunScript", "RunTapirCommand",
}


class Step(BaseModel):
    model_config = ConfigDict(extra="forbid")
    name: str = Field(description="Exact dispatch key returned by command search, not the native title.")
    params: dict[str, Any] | None = None


class BatchParameters(BaseModel):
    model_config = ConfigDict(extra="forbid")
    steps: list[Step] = Field(min_length=1, max_length=128)
    _prepared: list = PrivateAttr(default_factory=list)

    @model_validator(mode="after")
    def prepare(self):
        prepared = []
        for index, step in enumerate(self.steps):
            if step.name == BATCH_KEY or step.name not in TOOL_CALLABLE_REGISTRY:
                raise ValueError(f"Step {index}: unknown or recursive command; resolve its schema first.")
            entry = get_tool_entry(step.name)
            title = TOOL_DISCOVERY_CATALOG[step.name]["title"]
            if (title in EXCLUDED_TITLES or "Teamwork" in title or title.startswith(("Send", "Receive", "Pick"))
                    or entry.image_field or entry.image_list_field):
                raise ValueError(f"Step {index}: interactive, lifecycle, Teamwork or image command requires an individual call.")
            try:
                if entry.params_model:
                    params = entry.params_model.model_validate(step.params if step.params is not None else {})
                elif step.params:
                    raise ValueError("Command takes no parameters.")
                else:
                    params = None
            except Exception:
                raise ValueError(f"Step {index}: invalid parameters; retrieve the command schema.") from None
            prepared.append((step.name, entry, params))
        self._prepared = prepared
        return self


def _failed(value):
    if isinstance(value, dict):
        if value.get("success") is False or ("error" in value and value["error"] is not None):
            return True
        return any(_failed(item) for item in value.values())
    if isinstance(value, list):
        return any(_failed(item) for item in value)
    return False


def execute_batch(conn_header, params: BatchParameters):
    # The outer dispatch retains one job and holds the shared port lock across
    # the whole plan, including deferred Zone read-back.
    results = []
    completed = 0
    for index, (name, entry, parameters) in enumerate(params._prepared):
        try:
            arguments = {"conn_header": conn_header}
            if entry.params_model:
                arguments["params"] = parameters
            value = entry.callable(**arguments)
        except Exception:
            results.append({"step": index, "name": name, "status": "uncertain",
                            "message": "Execution outcome uncertain. Inspect model before retrying; no automatic retry performed."})
            return {"status": "uncertain", "atomic": False, "completedSteps": completed,
                    "attemptedSteps": index + 1, "totalSteps": len(params.steps), "results": results}
        failed = _failed(value)
        results.append({"step": index, "name": name, "status": "failed" if failed else "completed", "result": value})
        if failed:
            return {"status": "failed", "atomic": False, "completedSteps": completed,
                    "attemptedSteps": index + 1, "totalSteps": len(params.steps), "results": results}
        completed += 1
    return {"status": "completed", "atomic": False, "completedSteps": completed,
            "attemptedSteps": completed, "totalSteps": len(params.steps), "results": results}


def register_batch():
    register_tool_for_dispatch(
        execute_batch, name=BATCH_KEY, title="ExecutePreparedBatch",
        description="Fast ordered batch of up to 128 prepared command steps on one Archicad instance. "
        "Resolve all step schemas upfront. All inputs are validated before the first dispatch. Use array inputs "
        "within each step. Executes sequentially, holds a shared port lock, retains one background job, stops "
        "on failure/uncertainty, never retries a write. NOT atomic: completed native operations remain committed. "
        "Results contain complete native data, without automatic pagination. No references between step results: "
        "split dependent stages when later operations need IDs created by an earlier step. Image and interactive "
        "commands require individual calls. After a timeout use archicad_get_job; do not resubmit the batch.",
        params_model=BatchParameters,
    )
