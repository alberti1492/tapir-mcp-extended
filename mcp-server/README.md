# Tapir MCP 99.0.7

For Archicad 29 and Tapir 99.0 build `99.0-20261109.1`. This update keeps the 806 native commands, both supported curtain-wall, stair and railing edit formats, prepared batches and deferred zone verification.

The MCP integrates MultiConn 0.10.0 and the Tapir 2.0 pagination rules from upstream v0.7.1. Both existing tool names for each of the three deletion commands now route to Tapir and accept `dryRun: true`. Omitting `dryRun` keeps the native command's existing behavior.

With Python 3.12 or 3.13, create a virtual environment and install the hash-locked dependencies and the included wheel. You can then point your existing MCP entry at the virtual environment's Python and set its first argument to the absolute path of `scripts/run_server.py`. Keep `TAPIR_MCP_CATALOG_VERSION=99.0`. Run that launcher with `--check` to validate the command schemas before restarting your MCP client.

[Upstream v0.7.1 release notes](https://github.com/SzamosiMate/tapir-archicad-MCP/releases/tag/v0.7.1)

Command discovery supports groups, keyword phrases, ranked results, synonyms and query_id paging. The legacy query/limit search inputs are also accepted. elements_query combines type, property, layer and classification conditions with nested AND/OR expressions. Resolve its schema before execution. See COMMAND-DISCOVERY.md for ranked-search usage.
