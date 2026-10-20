"""Verify MCP discovery for every staged command, with optional read-only live check."""

import argparse
import asyncio
import importlib.util
import json
import os
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
spec = importlib.util.spec_from_file_location("versioned", ROOT / "scripts" / "run_versioned.py")
versioned = importlib.util.module_from_spec(spec)
spec.loader.exec_module(versioned)


async def check(live):
    from fastmcp import Client
    import archicad_mcp.tapir as tapir
    from archicad_mcp.tapir import parser

    versioned.configure_catalog()
    from archicad_mcp.server import create_server
    expected = {c["name"] for c in tapir.COMMANDS}
    result = {}
    async with Client(create_server({"ARCHICAD_MCP_SEARCH": "0"})) as client:
        tools = await client.list_tools()
        actual = {t.name for t in tools}
        missing = sorted(expected - actual)
        if missing:
            raise RuntimeError(f"Commands missing from MCP: {missing}")
        result["discovery"] = {"tapir_commands": len(expected), "mcp_tools": len(actual), "missing": missing}
        if live:
            connection = await client.call_tool("TestConnection", {})
            result["connection"] = connection.data
            # Newly cataloged since 1.5.9; read-only and supported by 1.7.0.
            response = await client.call_tool("GetIFCExportTranslators", {})
            result["readonly_command"] = {"name": "GetIFCExportTranslators", "is_error": response.is_error}
    async with Client(create_server({"ARCHICAD_MCP_SEARCH": "1"})) as client:
        response = await client.call_tool("search_tools", {"query": "SetZoneSettings"})
        result["search"] = {"finds_180_zone_command": "SetZoneSettings" in str(response)}
        if not result["search"]["finds_180_zone_command"]:
            raise RuntimeError("Search did not expose the 1.8.0 Zone command")
    return result


if __name__ == "__main__":
    options = argparse.ArgumentParser()
    options.add_argument("--live", action="store_true", help="Only queries connection metadata and IFC translator names")
    options.add_argument("--output", type=Path)
    args = options.parse_args()
    data = asyncio.run(check(args.live))
    serialized = json.dumps(data, indent=2, ensure_ascii=False, default=str) + "\n"
    if args.output:
        args.output.write_text(serialized)
    print(serialized, end="")
