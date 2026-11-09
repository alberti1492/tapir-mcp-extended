# Tapir 99.0 + MCP 99.0.2 — Archicad 29

This is our custom fork of Tapir 2.0.0 (bb71abf), retaining our native extensions. 806 Tapir commands, 54 official wrappers, plus workflow_execute_batch: 861 dispatch keys. Individual command availability still depends on Archicad version; AC30-only commands do not work in AC29.

## Windows installation

Extract the full ZIP to a permanent folder, e.g. C:\Dev\tapir99. In Archicad 29 Add-On Manager replace the old Tapir with addon/TapirAddOn_AC29_Win.apx. Load one Tapir copy only. Save your project and restart Archicad yourself if required. Expected native version 99.0, build 99.0-20261109.1.

Install Python 3.12 x64, open PowerShell in this folder and run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\setup-windows.ps1 -CatalogVersion 99.0
```

Replace the existing archicad-mcp entry in %USERPROFILE%\.codex\config.toml with the entry printed by the script. Preserve other servers/settings. Do not add a second entry. Example:

```toml
[mcp_servers.archicad-mcp]
enabled = true
command = "C:/Dev/tapir99/mcp-server/.venv/Scripts/python.exe"
args = ["C:/Dev/tapir99/mcp-server/scripts/run_server.py", "--async-threshold-seconds", "15"]
[mcp_servers.archicad-mcp.env]
TAPIR_MCP_CATALOG_VERSION = "99.0"
```

Fully quit and reopen Codex. MCP and Archicad run locally on the same computer. Ask Codex to discover Archicad, resolve/call app_get_add_on_version and inspect archicad_get_extended_catalog. The MCP rejects 99.0 native operations against another native build. Discovery/version reads remain available.

## Fast modelling workflow

Discover once; search only necessary commands; retrieve their schemas together with archicad_get_command_schemas. Calculate all geometry outside Archicad. Create arrays of elements per type. Submit multiple prepared steps through archicad_call_tool using name workflow_execute_batch and arguments {port, params:{steps:[{name,params}]}}. Resolve the batch schema first.

All steps are validated before native execution; one retained job covers the plan. Up to 128 command steps, each with native array inputs. Commands execute in order under a shared port lock. A plan is NOT atomic: each native command has its own transaction/undo behavior and earlier changes remain if later steps fail. Execution stops after a failed result or uncertain transport response. No automatic write retries. After timeout, inspect archicad_get_job and the model before retrying. Dependent operations needing newly created IDs must be split into stages. Image and interactive/lifecycle commands use individual calls. Batch results contain full native data; request only necessary queries.

Shared OS locks coordinate compatible 99.0 MCP processes for the same local user/port, including whole batches. They do not protect against manual edits or unrelated/older API clients. They serialize model writes; they do not make one Archicad instance execute geometry commands in parallel. Zone quantity read-back verification is retained. A cached native-build check adds at most one version read per five-second interval per connection.

## Scope and verification

The Mac add-on retains the existing unfinished ViewportComponents prototype unchanged. Its unique/edit/explode/CMD+K issues remain unresolved. The Windows add-on excludes this Mac-only interface. This package does not start/restart Archicad or send/receive Teamwork. No user project data or credentials are included. Build/schema tests are distinct from live modelling verification. Use a disposable, user-approved test project for Windows live tests.

## Build from source on Windows

Install VS2022 Desktop C++ tools, v143 x64, Windows SDK, CMake and Python3.12. Use x64 Developer PowerShell, then run .\scripts\build-windows.ps1. It downloads AC29 DevKit 29.3000. The generated .apx is copied to addon/. Full source and locked MCP dependencies are included. Do not disable failing checks to obtain a package.

## Mac installation

Use the separately supplied Tapir_99.0_AC29_Mac_MCP_20261109.zip. Replace the old bundle in the existing Add-Ons location; load one copy and restart Archicad yourself after saving. Install this MCP source in its own environment, configure the matching Python and scripts/run_server.py paths, set TAPIR_MCP_CATALOG_VERSION=99.0 and restart the MCP host. Keep previous files/configuration for rollback.

See [COVERAGE-2.0.md](COVERAGE-2.0.md) for the upstream comparison. Each of `ModifyCurtainWalls`, `ModifyRailings` and `ModifyStairs` accepts either its standard upstream input or the detailed `elementsWithSettings` input, one format per call. Run `UpdateZones` separately and wait for its deferred update before changing the selection or reading geometry.
