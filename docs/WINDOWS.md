# Windows setup — Archicad 29/30 x64

## Install the add-on

1. Download the matching artifact from this private repository's **Actions → Windows add-on and MCP** successful run. Unzip both the GitHub artifact and its contained add-on ZIP.
2. Open **Options → Add-On Manager → Edit List of Available Add-Ons → Add**, and select `TapirAddOn_AC29_Win.apx` (or AC30).
3. Replace any previous Tapir version; load one copy only. Restart Archicad if requested by Add-On Manager. Then open your intended test project in one instance.

Do not install an AC30 add-on into AC29, or use the Mac `.bundle` on Windows. This is a custom development build; Windows live model behaviour must be checked in a disposable test project before working on production models.

## Install the MCP server

Install Python 3.12 x64 from [python.org](https://www.python.org/downloads/windows/). Clone or download this entire repository into a local directory, for example `C:\Dev\tapir-mcp-extended`. In PowerShell from that directory run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\setup-windows.ps1
```

This invocation permits only that script to run in the new process; it does not change the saved execution policy. The script creates `mcp-server\.venv`, installs hash-locked dependencies, installs the local server and runs its offline tests. It prints a client configuration entry. No Archicad project is changed and no client configuration is overwritten.

For a client using a JSON `mcpServers` configuration, adapt the path:

```json
{
  "mcpServers": {
    "archicad-mcp": {
      "command": "C:/Dev/tapir-mcp-extended/mcp-server/.venv/Scripts/python.exe",
      "args": ["C:/Dev/tapir-mcp-extended/mcp-server/scripts/run_server.py"],
      "env": {"ARCHICAD_MCP_TAPIR_VERSION": "1.8.0", "ARCHICAD_PORT": "19723"}
    }
  }
}
```

For Codex, use the TOML entry printed by the setup script. Replace the old server entry rather than adding a second one. Fully quit/reopen the MCP host after changing the server or its code; leave Archicad running.

If a different Archicad JSON port is in use, set `ARCHICAD_PORT` to that port. Removing the variable enables discovery over 19723–19743. The server connects to local Archicad on the same computer via `127.0.0.1`; this setup does not expose Archicad to the network.

## Check the connection

Ask your MCP client to run `TestConnection`, `GetProjectInfo` and `GetAddOnVersion`. Expected Tapir version is `1.8.0`, build ID `1.8.0-zone-fix-20261017.2`, catalogue `1.8.0`. After Zone edits that affect quantities, the server waits for native recalculation and reports `quantitiesVerified` with `quantityVerificationMethod` when checked. A timeout is not permission to repeat a creation: inspect the project first.

## Build locally

Install Visual Studio 2022 with Desktop development with C++, MSVC v143 x64, Windows SDK, CMake and Python. Open an **x64 Developer PowerShell for VS 2022** in this repository:

```powershell
.\scripts\build-windows.ps1 -ArchicadVersion 29
.\scripts\build-windows.ps1 -ArchicadVersion 30
```

The script downloads the matching official Graphisoft DevKit (unless `-DevKitSupport C:\path\Support` is supplied), compiles with v143 and packages the `.apx` under `dist/`. A Windows compiler and resource compiler are required; renaming a Mac binary cannot produce a Windows add-on.

The Actions workflow performs the same build on a Windows runner and stores artifacts. It performs no live Archicad model tests because Archicad is not installed on the hosted runner.
