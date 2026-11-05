# Windows Codex handoff

Download [the AC29 x64 installation pack](packages/windows/Tapir_99.0_AC29_Windows_MCP_20261105.zip) from the private repository branch `build/tapir-99.0-20261105`. Use **Download raw** if downloading from the file page. Verify it against [the package checksum](RELEASE-99-SHA256.json).

Extract to a permanent directory and follow `START-HERE.md`. The archive contains the AC29 x64 APX, MCP source and wheel, locked dependencies, and build and setup scripts. Update the existing Archicad MCP entry and ask the user before restarting Archicad.

After activation, use read-only discovery to verify native build `99.0-20261105.1`, MCP `99.0.1`, and catalog `99.0`. The build and automated tests passed. Live model verification is pending.
