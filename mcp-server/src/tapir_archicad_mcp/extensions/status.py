"""Expose the loaded compatibility catalog without accessing the model."""
from typing import Annotated
from mcp.types import CallToolResult, ToolAnnotations
from tapir_archicad_mcp.images import build_result
from tapir_archicad_mcp.app import mcp
from tapir_archicad_mcp.extensions.catalog import CATALOG_VERSION
from tapir_archicad_mcp.extensions.registration import commands


@mcp.tool(
    name="archicad_get_extended_catalog",
    title="Extended Tapir Catalog Status",
    description="Reports MCP base version and extended native schema catalog. This does not verify the loaded Archicad add-on; use discovery and GetAddOnVersion for that.",
    annotations=ToolAnnotations(readOnlyHint=True, destructiveHint=False, idempotentHint=True, openWorldHint=False),
)
def catalog_status() -> Annotated[CallToolResult, dict]:
    return build_result({
        "mcpBase": "SzamosiMate/tapir-archicad-MCP v0.6.8",
        "extendedVersion": "99.0.2",
        "nativeSchemaVersion": CATALOG_VERSION,
        "nativeCommands": len(commands()),
        "features": ["native images", "background jobs", "pagination", "cross-process per-port serialization", "prevalidated multi-command batches", "bulk schema lookup", "native build guard", "deferred zone verification"],
        "zoneVerificationNeverRepeatsWrite": True,
        "componentsPrototypeFixed": False,
    })
