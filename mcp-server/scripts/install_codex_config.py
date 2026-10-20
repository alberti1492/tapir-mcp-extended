"""Print a host-specific Codex MCP stanza; never edits client configuration."""
import json
from pathlib import Path
import os
ROOT = Path(__file__).resolve().parents[1]
python = ROOT / ".venv" / ("Scripts/python.exe" if os.name == "nt" else "bin/python")
print("[mcp_servers.archicad-mcp]")
print("command = " + json.dumps(str(python)))
print("args = " + json.dumps([str(ROOT / "scripts/run_server.py")] ))
print("enabled = true")
