import json
import os
from pathlib import Path
import subprocess
import sys
import time
from types import SimpleNamespace
from unittest.mock import Mock

import pytest
from pydantic import BaseModel, ConfigDict, ValidationError

import tapir_archicad_mcp.tools  # noqa: F401
from tapir_archicad_mcp.extensions.batch import BatchParameters, execute_batch
from tapir_archicad_mcp.extensions.dispatch import port_lock
from tapir_archicad_mcp.tools.tool_registry import TOOL_CALLABLE_REGISTRY, TOOL_DISCOVERY_CATALOG


class Payload(BaseModel):
    model_config = ConfigDict(extra="forbid", strict=True)
    value: int


@pytest.fixture
def writes(monkeypatch):
    call = Mock(return_value={"executionResults": [{"success": True}]})
    entry = SimpleNamespace(callable=call, params_model=Payload, image_field=None, image_list_field=None)
    monkeypatch.setitem(TOOL_CALLABLE_REGISTRY, "test_write", entry)
    monkeypatch.setitem(TOOL_DISCOVERY_CATALOG, "test_write", {"title": "TestWrite"})
    return call


def plan(*values):
    return {"steps": [{"name": "test_write", "params": {"value": v}} for v in values]}


def test_batch_validates_all_steps_before_any_write(writes):
    with pytest.raises(ValidationError):
        BatchParameters.model_validate(plan(1, "invalid"))
    writes.assert_not_called()


def test_order_and_complete_result_without_automatic_retry(writes):
    result = execute_batch(object(), BatchParameters.model_validate(plan(1, 2, 3)))
    assert result["status"] == "completed" and result["completedSteps"] == 3
    assert result["atomic"] is False
    assert [c.kwargs["params"].value for c in writes.call_args_list] == [1, 2, 3]


def test_partial_native_failure_stops_remaining_steps(writes):
    writes.side_effect = [{"success": True}, {"executionResults": [{"success": False, "error": {"code": -1}}]}]
    result = execute_batch(object(), BatchParameters.model_validate(plan(1, 2, 3)))
    assert result["status"] == "failed"
    assert result["completedSteps"] == 1 and result["attemptedSteps"] == 2
    assert writes.call_count == 2


def test_lost_response_is_uncertain_and_never_repeated(writes):
    writes.side_effect = TimeoutError("PRIVATE-TRANSPORT-DATA")
    result = execute_batch(object(), BatchParameters.model_validate(plan(1, 2)))
    assert result["status"] == "uncertain" and result["attemptedSteps"] == 1
    assert "PRIVATE-TRANSPORT-DATA" not in json.dumps(result)
    writes.assert_called_once()


def test_batch_rejects_recursion_and_lifecycle_calls():
    for key in ["workflow_execute_batch", "app_quit_archicad", "elements_update_zones", "tapir_pick_library_part"]:
        with pytest.raises(ValidationError):
            BatchParameters.model_validate({"steps": [{"name": key}]})


def test_native_batch_retains_array_and_numeric_values():
    from tapir_archicad_mcp.extensions.registration import commands
    # Exact native schemas still govern every inner command.
    key = next(k for k, v in TOOL_DISCOVERY_CATALOG.items() if v["title"] == "SetLibraryPartScripts")
    args = {"libraryParts": [{"name": "Table.gsm", "scripts": {"3d": "BLOCK 1,2,3"}}]}
    batch = BatchParameters.model_validate({"steps": [{"name": key, "params": args}]})
    assert batch._prepared[0][2].root == args
    assert len(commands()) == 848


def test_shared_port_lock_blocks_a_separate_process_and_is_reentrant(tmp_path):
    ready = tmp_path / "ready"
    acquired = tmp_path / "acquired"
    script = (
        "from pathlib import Path\n"
        "from tapir_archicad_mcp.extensions.dispatch import port_lock\n"
        f"Path({str(ready)!r}).write_text('ready')\n"
        "with port_lock(19743):\n"
        f" Path({str(acquired)!r}).write_text('acquired')\n"
    )
    with port_lock(19743):
        with port_lock(19743):
            process = subprocess.Popen([str(Path(sys.executable).absolute()), "-c", script], env=os.environ.copy())
            deadline = time.monotonic() + 10
            while not ready.exists() and time.monotonic() < deadline:
                time.sleep(0.02)
            assert ready.exists()
            time.sleep(0.15)
            assert not acquired.exists()
    assert process.wait(timeout=10) == 0
    assert acquired.exists()


def test_build_guard_rejects_old_addon_before_model_dispatch(monkeypatch):
    from tapir_archicad_mcp.extensions import build_guard
    monkeypatch.setattr(build_guard, "CATALOG_VERSION", "99.0")
    build_guard._verified.clear()
    header = SimpleNamespace(core=SimpleNamespace(post_tapir_command=Mock(return_value={"version": "1.9.0"})))
    with pytest.raises(ValueError, match="No requested model command was dispatched"):
        build_guard.ensure_matching_build(header)
    header.core.post_tapir_command.assert_called_once_with(command="GetAddOnVersion", parameters={})


def test_build_guard_caches_matching_build_for_fast_followup_calls(monkeypatch):
    from tapir_archicad_mcp.extensions import build_guard
    monkeypatch.setattr(build_guard, "CATALOG_VERSION", "99.0")
    build_guard._verified.clear()
    header = SimpleNamespace(core=SimpleNamespace(post_tapir_command=Mock(return_value={"version": "99.0", "buildId": "99.0-20261126.1"})))
    build_guard.ensure_matching_build(header)
    build_guard.ensure_matching_build(header)
    assert header.core.post_tapir_command.call_count == 1


def test_bulk_schema_lookup_deduplicates_known_commands():
    from tapir_archicad_mcp.extensions.schemas import command_schemas
    result = command_schemas(["app_get_add_on_version", "workflow_execute_batch", "app_get_add_on_version"])
    assert [x["name"] for x in result.structured_content["commands"]] == ["app_get_add_on_version", "workflow_execute_batch"]


@pytest.mark.parametrize(("title", "standard", "element_type"), [
    ("ModifyCurtainWalls", "curtainWallsWithDetails", "CurtainWall"),
    ("ModifyRailings", "railingsWithDetails", "Railing"),
    ("ModifyStairs", "stairsWithDetails", "Stair"),
])
def test_native_and_standard_modification_formats_are_mutually_exclusive(title, standard, element_type):
    from tapir_archicad_mcp.extensions.registration import parameter_model

    model = parameter_model(title)
    element = {"elementId": {"guid": "00000000-0000-0000-0000-000000000001"}}
    native = {"elementsWithSettings": [{**element, "nativeSettings": {"elementType": element_type}}]}
    basic = {standard: [element]}
    assert model.model_validate(native).root == native
    assert model.model_validate(basic).root == basic
    with pytest.raises(ValidationError):
        model.model_validate({**native, **basic})
