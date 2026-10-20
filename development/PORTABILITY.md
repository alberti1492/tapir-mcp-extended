# Cross-platform packaging verification

The portable repository preserves the native add-on source from the verified Mac `.2` build. Windows support adds v143/VS2022 build scripts and AC29/AC30 Actions jobs. The Python server now packages its catalogue selection inside the importable module, so the installed `archicad-mcp` entry point works on Windows as well as source checkouts. Its configuration printer selects `.venv/Scripts/python.exe` on Windows and `.venv/bin/python` on Mac.

Runtime and packaging dependencies are exported from `mcp-server/uv.lock` to a hash-locked requirements file. No existing Mac installation is modified by this repository preparation.

The native `.apx` must compile on a Windows runner before it is described as built. Windows live geometry testing is a separate, subsequent check. See Actions for current build results; earlier Mac validation in `VALIDATION-1.8.0.json` remains historical evidence only.

## Windows result — 20 October 2026

AC29 and AC30 x64 `.apx` builds passed using Visual Studio 2022/v143 on Windows Server 2022. The Windows MCP job passed all 12 tests, discovered 316 commands / 318 tools and built the platform-independent wheel. The Linux source/schema contract job passed, including 24 native/advanced schema checks and documentation consistency.

Verified source commit: `6cf762d14a6af75cbed7e323000783ee30d13e9c`. See WINDOWS-VALIDATION.json for workflow links and SHA256 hashes. The generated empty railing codec explicitly marks unused parameters; runtime logic is unchanged. A setup preflight was also corrected to check SDK header ACAPinc.h rather than project header APIEnvir.h.

Both artifacts were downloaded, checked against GitHub artifact digests, and inspected as Windows PE x64 binaries. The complete Windows test kit was archive-tested and includes both binaries, portable MCP source, setup script, locked requirements and installation instructions. It is committed under packages/windows so it does not expire with Actions artifact storage.

No live Windows Archicad model test was performed. No existing Mac installation or project was modified.
