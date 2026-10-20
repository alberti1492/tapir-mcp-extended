"""Start the upstream MCP server with a catalog matching the loaded Tapir add-on.

No Archicad model data is changed. Only GetAddOnVersion is used at startup.
Set ARCHICAD_MCP_TAPIR_VERSION to a staged version to inspect a catalog offline.
"""

import json
import os
from pathlib import Path
import re
import sys

PACKAGE = Path(__file__).resolve().parent


def version_key(value):
    match = re.fullmatch(r"v?(\d+)\.(\d+)\.(\d+)(?:[-+].*)?", value or "")
    return tuple(map(int, match.groups())) if match else None


def available_catalogs():
    base = PACKAGE / "tapir"
    catalogs = {(base / "TAPIR_VERSION").read_text().strip(): base}
    for candidate in (base / "catalogs").iterdir():
        if candidate.is_dir() and (candidate / "TAPIR_VERSION").is_file():
            version = (candidate / "TAPIR_VERSION").read_text().strip()
            if version_key(version):
                catalogs[version] = candidate
    return catalogs


def choose_catalog(catalogs, installed, requested="auto"):
    if requested != "auto":
        if requested not in catalogs:
            raise ValueError(f"Catalog {requested!r} is not staged; available: {', '.join(sorted(catalogs))}")
        return requested
    installed_key = version_key(installed)
    compatible = [v for v in catalogs if installed_key and version_key(v) <= installed_key]
    # The complete latest catalog remains discoverable while Archicad is closed.
    if installed_key and not compatible:
        raise ValueError(f"No staged catalog supports Tapir {installed}; update the Tapir add-on")
    return max(compatible or catalogs, key=version_key)


def configure_catalog():
    import archicad_mcp.tapir as tapir
    from archicad_mcp.tapir import client, parser

    requested = os.environ.get("ARCHICAD_MCP_TAPIR_VERSION", "auto").strip()
    installed = None
    if requested == "auto":
        previous_timeout = os.environ.get("ARCHICAD_TIMEOUT")
        try:
            os.environ["ARCHICAD_TIMEOUT"] = "3"
            installed = client.installed_tapir_version()
        finally:
            if previous_timeout is None:
                os.environ.pop("ARCHICAD_TIMEOUT", None)
            else:
                os.environ["ARCHICAD_TIMEOUT"] = previous_timeout

    catalogs = available_catalogs()
    selected = choose_catalog(catalogs, installed, requested)
    parser.HERE = catalogs[selected]
    tapir.COMMANDS = parser.tapir_commands()
    status = {
        "tapir_installed": installed,
        "tapir_definitions": selected,
        "tapir_commands": len(tapir.COMMANDS),
        "staged_catalogs": sorted(catalogs, key=version_key),
        "selection": requested,
    }
    print("archicad-mcp catalog: " + json.dumps(status), file=sys.stderr)
    return status


def main():
    status = configure_catalog()
    if sys.argv[1:] == ["--check"]:
        print(json.dumps(status, indent=2))
        return
    if sys.argv[1:]:
        raise SystemExit("Usage: run_versioned.py [--check]")
    from archicad_mcp.server import main as start_server
    start_server()


if __name__ == "__main__":
    main()
