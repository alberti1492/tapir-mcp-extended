# Tapir 1.9.0 — AC29 Windows + extended MCP

This is an isolated Windows build branch. **Use `build-inputs.zip`, not the inherited loose 1.8.0 source directories.** The archive contains the matching native Tapir 1.9.0 source, updated MCP `0.6.7+tapir190.1`, locked dependencies, setup/build scripts and installation instructions.

Read [WINDOWS-CODEX-HANDOFF.md](WINDOWS-CODEX-HANDOFF.md) for Windows Codex instructions.

The [Windows package workflow](https://github.com/alberti1492/tapir-mcp-extended/actions/workflows/windows190.yml) builds and tests a ready-to-install package. Download the artifact `Tapir-1.9.0-AC29-Windows-MCP-Extended` from a successful run. Build success is separate from live testing inside Windows Archicad.

The 452-command native Tapir source matches the Mac 1.9.0 build. The separate unfinished Mac-only Components prototype is excluded. No existing model is modified by the build workflow.
