# Ready package now available

The Windows build passed. You may install the complete `packages/windows/Tapir_1.9.0_AC29_Windows_MCP_0.6.7_Extended_20261029.zip` directly instead of compiling. Extract it into a permanent directory and follow its `START-HERE.md`. It contains the built `.apx`, updated MCP, full source and scripts. See `development/WINDOWS-190-VALIDATION.json`. Live Windows model verification remains outstanding. Instructions below allow rebuilding the exact snapshot.

# Windows Codex handoff — Tapir 1.9.0 / Archicad 29

This dedicated build branch contains the exact portable native/MCP source snapshot in `build-inputs.zip`. The older loose files inherited from main are historical 1.8.0; do not build those. Extract this archive and work inside `kit/`.

## Goal

Build a Windows x64 Archicad 29 `.apx` corresponding to Mac Tapir `1.9.0-upstream-20261026.1`, package it with MCP `0.6.7+tapir190.1` and verify the Windows connection. Keep project geometry unchanged during initial verification. Do not restart/close Archicad or open another project without the user's explicit permission.

## Get source

Clone the private repository and switch to branch `build/tapir-190-ac29-windows-20261029`. With authenticated GitHub CLI:

```powershell
gh repo clone alberti1492/tapir-mcp-extended
cd tapir-mcp-extended
git switch build/tapir-190-ac29-windows-20261029
Expand-Archive .\build-inputs.zip .\kit
```

Or download the branch ZIP from GitHub, extract it, then expand `build-inputs.zip`. If a `kit` folder already exists, preserve local changes and use another output directory rather than overwriting it.

## Prerequisites and build

Python 3.12 x64 with launcher, CMake, Visual Studio 2022 Build Tools with Desktop development with C++, MSVC v143 x64 and Windows SDK. Use **x64 Developer PowerShell for VS 2022**. No license, token or user configuration is embedded in the archive.

```powershell
cd kit
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\setup-windows.ps1 -CatalogVersion 1.9.0
.\scripts\build-windows.ps1
```

The build script downloads Graphisoft AC29 DevKit 29.3000 and compiles with warnings as errors. To use an installed matching DevKit:

```powershell
.\scripts\build-windows.ps1 -DevKitSupport 'C:\Dev\AC29\Support'
```

Expected binary: `kit/addon/TapirAddOn_AC29_Win.apx`. Expected native version: `1.9.0`, build ID `1.9.0-upstream-20261026.1-win20261029.1`. The suffix distinguishes the Windows build, while native command source matches the Mac 452-command snapshot.

Additional offline native contracts (use the venv created above):

```powershell
.\mcp-server\.venv\Scripts\python.exe -m pytest .\archicad-addon\Test\test_native_schemas.py .\archicad-addon\Test\test_advanced_native_schemas.py -q
```

The GitHub workflow `.github/workflows/windows190.yml` runs the same build plus MCP tests, catalog check, wheel build and PE x64 validation. A successful run publishes a complete installation ZIP and test evidence. Inspect failures and fix the affected source in `kit/`; rebuild the source archive if committing a fix. Do not silently disable tests or warnings.

## Install and verify

Follow `kit/START-HERE.md`. Keep a backup of the previous add-on and MCP entry. Load only one Tapir copy. Any Archicad restart is a user-authorized step. For Codex, replace the existing server configuration rather than adding a second server. Restart Codex after the MCP update.

Read-only live verification: `discovery_list_active_archicads`, resolve schema, call `app_get_add_on_version`, then `archicad_get_extended_catalog`. Expected 452 Tapir + 54 official wrappers, 506 total dispatchable commands. Do not confuse schema presence with native command availability. Discover the port rather than hardcoding it. Do not send/receive Teamwork.

Native live Windows modelling is a separate test, not proven by build/schema success. Use a user-approved disposable project before mutations; test zone quantities after size changes, representative curtain wall/railing/stair settings, GDL scripts and design-option reads/writes. Verify geometry/dimensions and quantities, not just successful responses. If a mutation times out, inspect completion/retained jobs before retrying it.

## Explicit limitations

- This snapshot deliberately excludes the separate unfinished Mac-only `ViewportComponents` module/UI. It is not one of the 452 Tapir commands. Unique/edit/explode/CMD+K problems in that prototype remain unresolved; do not claim Windows Components support.
- `GetCurrentViewImage` requires AC30; AC29 supports other available preview image commands.
- No Windows runtime/model verification has been performed at source handoff time. Inspect the generated build report for actual CI results.
- Do not upload project files, Teamwork URLs with embedded credentials, logs containing tokens, complete user configuration, virtual environments, or DevKits to GitHub or installation archives.

## Package locally if needed

Copy the built `addon/`, `mcp-server/`, `scripts/`, `START-HERE.md`, `PROVENANCE.json` and licenses into a clean release folder. Exclude `.venv`, `.runtime`, caches, local configs and `build/`. Native source may also be included. Record binary SHA256 and actual test counts in `BUILD-VALIDATION.json`, identifying unperformed live tests. Zip the clean folder and test extraction/setup. Never substitute the old 1.8.0 binary or a renamed Mac bundle.
