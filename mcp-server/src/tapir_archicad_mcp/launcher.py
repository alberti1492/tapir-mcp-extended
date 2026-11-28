"""Portable launcher. --check is offline and never opens Archicad."""
import json
import sys
from pathlib import Path

import tapir_archicad_mcp.model_configuration  # noqa: F401


def check_catalog():
    from jsonschema import Draft7Validator
    import tapir_archicad_mcp.tools  # noqa: F401
    from tapir_archicad_mcp.extensions.catalog import CATALOG_VERSION
    from tapir_archicad_mcp.tools.tool_registry import TOOL_CALLABLE_REGISTRY, TOOL_DISCOVERY_CATALOG, get_tool_input_schema
    for key in TOOL_DISCOVERY_CATALOG:
        Draft7Validator.check_schema(get_tool_input_schema(key))
    native = len({
        TOOL_DISCOVERY_CATALOG[key]["title"]
        for key, entry in TOOL_CALLABLE_REGISTRY.items()
        if entry.callable.__module__.endswith("extensions.registration")
        or ".generated.tapir." in entry.callable.__module__
    })
    official = sum('.generated.official.' in entry.callable.__module__ for entry in TOOL_CALLABLE_REGISTRY.values())
    return {'mcpBase': 'v0.7.1', 'extendedVersion': '99.0.7', 'nativeSchemaVersion': CATALOG_VERSION, 'tapirCommands': native, 'officialCommands': official, 'validSchemas': len(TOOL_DISCOVERY_CATALOG), 'images': True, 'jobs': True}


def main():
    if sys.argv[1:] == ['--check']:
        print(json.dumps(check_catalog(), indent=2))
        return
    from tapir_archicad_mcp.server import main as serve
    serve()
