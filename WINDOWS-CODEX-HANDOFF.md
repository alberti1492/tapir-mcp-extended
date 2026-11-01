## Ready Windows package

You may install packages/windows/Tapir_99.0_AC29_Windows_MCP_20261101.zip directly. Extract into a permanent folder and follow START-HERE.md. Native compilation and190 MCP tests passed; live modelling remains to be verified. Mac host sources are included for reproducibility, but Windows excludes that Mac-only Components UI.

# Windows Codex handoff — Tapir 99.0 / MCP 99.0.0

Repository: alberti1492/tapir-mcp-extended. Branch: **build/tapir-99.0-20261101**.

1. Clone/switch to this branch (or download its ZIP).
2. Extract build-inputs.zip into a new kit folder. Preserve any existing local changes. **Do not build the older loose source folders inherited from main.**
3. Read kit/START-HERE.md and kit/PROVENANCE.json.
4. Install Python3.12 x64 and VS2022 C++/v143 x64 +Windows SDK +CMake. Use x64 Developer PowerShell. Run kit/scripts/setup-windows.ps1 (catalog99.0), then kit/scripts/build-windows.ps1. The script downloads AC29 DevKit29.3000.
5. Run MCP tests, native contracts and catalog validation as in the Windows99 workflow. Inspect failures; do not disable tests/warnings to obtain a build.
6. Use the ready-made 99.0 installation ZIP instead if available under packages/windows. Extract into a permanent folder. It includes .apx, MCP, source, dependencies and installation instructions.
7. Install only the AC29 .apx, load one Tapir copy, and replace the existing Codex MCP entry. Restart Archicad only with explicit user authorization; restart Codex after the MCP update. Expected native99.0/build99.0-20261101.1; MCP99.0.0; catalog99.0.
8. First verify read-only discovery/version/catalog and a read-only workflow_execute_batch. The guard must reject another Tapir build before native model dispatch. Use a disposable user-approved project for live model tests: zones/quantities, railing and curtain wall geometry, stair settings, GDL and design options. Verify geometry/dimensions after creation and edits.

Use archicad_get_command_schemas once for all planned steps, arrays per element type, then workflow_execute_batch to reduce agent round trips. Batches hold a shared port lock across all steps, validate all parameters upfront, stop on failure/uncertainty and never retry writes. They are NOT atomic. A lost response requires retained-job/model inspection, not repeating the plan. Separate dependent stages requiring newly created IDs.

Shared locks coordinate compatible99.0 MCP processes; manual UI and unrelated API clients remain outside this coordination. No parallel geometry execution within one Archicad instance is promised. Windows live model tests have not been performed at handoff time. The Components prototype is retained unchanged in the Mac binary, with known issues; it is excluded on Windows. Never include project files, tokens/credential-bearing URLs, complete user configs, .venv or DevKits in uploads/packages. Do not send/receive Teamwork or restart/open Archicad without user permission.
