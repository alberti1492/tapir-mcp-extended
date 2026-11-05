# Tapir 99.0 AC29 packages

This build merges Tapir 1.8.0 and tapir-archicad-MCP 0.6.8 with our 99.0 extensions. Native build `99.0-20261105.1` pairs with MCP `99.0.1` and catalog `99.0`.

- [Mac universal pack](packages/mac/Tapir_99.0_AC29_Mac_MCP_20261105.zip). Extract it and follow `MAC-INSTALL.md`.
- [Windows x64 pack](packages/windows/Tapir_99.0_AC29_Windows_MCP_20261105.zip). Extract it and follow `START-HERE.md`.
- [Source archive](build-inputs.zip) and [SHA-256 checksums](RELEASE-99-SHA256.json).

The catalog retains all 576 prior native command keys and adds 84 native commands. The MCP has 715 dispatch keys including the prepared batch executor. Bulk schema lookup, shared locking, build verification, retained jobs, and deferred zone quantity checks remain available.

`ModifyCurtainWalls` accepts either `elementsWithSettings` for detailed native settings or `curtainWallsWithDetails` for the upstream fields. Supply exactly one per call.

Mac universal and Windows x64 compiled. Both platforms passed 192 MCP tests and 24 native schema tests with 29 subtests. Live Archicad modelling verification is pending. The Mac pack retains the Components prototype with its existing limitations.

[Mac validation](development/TAPIR99-MAC-VALIDATION.json) · [Windows validation](development/TAPIR99-WINDOWS-VALIDATION.json) · [Windows build](https://github.com/alberti1492/tapir-mcp-extended/actions/runs/42104265232)
