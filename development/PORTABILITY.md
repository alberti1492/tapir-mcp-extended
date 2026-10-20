# Cross-platform packaging verification

The portable repository preserves the native add-on source from the verified Mac `.2` build. Windows support adds v143/VS2022 build scripts and AC29/AC30 Actions jobs. The Python server now packages its catalogue selection inside the importable module, so the installed `archicad-mcp` entry point works on Windows as well as source checkouts. Its configuration printer selects `.venv/Scripts/python.exe` on Windows and `.venv/bin/python` on Mac.

Runtime and packaging dependencies are exported from `mcp-server/uv.lock` to a hash-locked requirements file. No existing Mac installation is modified by this repository preparation.

The native `.apx` must compile on a Windows runner before it is described as built. Windows live geometry testing is a separate, subsequent check. See Actions for current build results; earlier Mac validation in `VALIDATION-1.8.0.json` remains historical evidence only.
