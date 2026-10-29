# Ready Windows AC29 package

**Windows build succeeded on 29 October 2026.** [Download the complete installation ZIP](packages/windows/Tapir_1.9.0_AC29_Windows_MCP_0.6.7_Extended_20261029.zip) (open the file and choose **Download raw**). Extract it fully and follow `START-HERE.md`. This copy is committed and does not expire with Actions artifacts.

Validated on Windows: native AC29 x64 compilation, 180 MCP tests, 24 native contract tests with 29 subtests, catalog validation, wheel build, PE x64 header and archive checks. [Build evidence](development/WINDOWS-190-VALIDATION.json) and [workflow](https://github.com/alberti1492/tapir-mcp-extended/actions/runs/40864710551). **Live Windows Archicad modelling has not yet been tested.** The unfinished Mac-only Components prototype is excluded.

# Tapir 1.9.0 — AC29 Windows + extended MCP

This is an isolated Windows build branch. **Use `build-inputs.zip`, not the inherited loose 1.8.0 source directories.** The archive contains the matching native Tapir 1.9.0 source, updated MCP `0.6.7+tapir190.1`, locked dependencies, setup/build scripts and installation instructions.

Read [WINDOWS-CODEX-HANDOFF.md](WINDOWS-CODEX-HANDOFF.md) for Windows Codex instructions.

The [Windows package workflow](https://github.com/alberti1492/tapir-mcp-extended/actions/workflows/windows190.yml) builds and tests a ready-to-install package. Download the artifact `Tapir-1.9.0-AC29-Windows-MCP-Extended` from a successful run. Build success is separate from live testing inside Windows Archicad.

The 452-command native Tapir source matches the Mac 1.9.0 build. The separate unfinished Mac-only Components prototype is excluded. No existing model is modified by the build workflow.
