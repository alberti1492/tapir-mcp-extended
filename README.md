# Tapir 99.0 + MCP 99.0.0

Custom fork of upstream main **dd339fcc8a1d2439a6c10fe1d95bd7f7090a7fc2** (31 October 2026) with our native extensions retained. Native build ID **99.0-20261101.1**.

**Use build-inputs.zip or the packaged 99.0 downloads, not the inherited loose 1.8.0 directories in this build branch.** The source archive includes native source, the full MCP, locked dependencies, build/setup scripts, provenance and START-HERE.md.

[Windows/Codex handoff](WINDOWS-CODEX-HANDOFF.md). [Windows workflow](https://github.com/alberti1492/tapir-mcp-extended/actions/workflows/windows99.yml).

- 576 native Tapir commands +54 official wrappers +1 prepared batch dispatcher =631 searchable dispatch keys.
- Bulk schema lookup, ordered batches, background jobs, images and paging; shared per-port OS locks across compatible MCP processes; a cached native-build guard; retained Zone quantity verification.
- Batch input is validated upfront. Batches are sequential and **not atomic**; completed native steps remain committed on failure. Never replay uncertain writes.
- The unfinished Mac-only Components prototype is excluded and remains unresolved.
- Windows live model testing is separate from native compilation and automated tests. Source/catalog presence does not prove all commands are available in AC29.

No scripts in this package start/restart Archicad, send/receive Teamwork or include user project data/configuration. Follow START-HERE.md after extraction. Keep the old add-on/configuration for rollback.
