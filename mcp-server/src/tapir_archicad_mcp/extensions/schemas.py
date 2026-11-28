"""Resolve all schemas for a prepared plan in one tool round trip."""
from typing import Annotated
from pydantic import Field
from mcp.types import ToolAnnotations, CallToolResult
from tapir_archicad_mcp.images import build_result
from tapir_archicad_mcp.app import mcp
from tapir_archicad_mcp.tools.tool_registry import get_tool_input_schema


@mcp.tool(
    name="archicad_get_command_schemas",
    description="Retrieves exact schemas for several known command keys in one call. Resolve all commands needed "
    "for a modelling plan upfront, then reuse schemas and submit array-based steps with workflow_execute_batch.",
    annotations=ToolAnnotations(readOnlyHint=True, destructiveHint=False, idempotentHint=True, openWorldHint=False),
)
def command_schemas(command_names: Annotated[list[str], Field(min_length=1, max_length=128)]) -> CallToolResult:
    return build_result({"commands": [{"name": name, "input_schema": get_tool_input_schema(name)}
                                     for name in dict.fromkeys(command_names)]})
