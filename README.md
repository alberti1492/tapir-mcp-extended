# Tapir 99.0 packages ready

- **[Mac AC29 add-on](packages/mac/Tapir_99.0_AC29_Mac.zip)** — open and choose Download raw. Universal Intel/Apple Silicon; compiled and signature checked; existing Mac Components prototype retained unchanged.
- **[Complete Windows AC29 + MCP kit](packages/windows/Tapir_99.0_AC29_Windows_MCP_20261101.zip)** — open and choose Download raw, extract fully, follow START-HERE.md. Windows excludes the Mac-only Components UI.
- [Windows Codex handoff](WINDOWS-CODEX-HANDOFF.md); build-inputs.zip contains all native/MCP source and Mac host-integration source.

**190 MCP tests passed on Mac and Windows.** 24 native contracts plus29 subtests passed. [Mac evidence](development/TAPIR99-MAC-VALIDATION.json), [Windows evidence](development/TAPIR99-WINDOWS-VALIDATION.json), [checksums](RELEASE-99-SHA256.json). Windows native compilation: [41307942577](https://github.com/alberti1492/tapir-mcp-extended/actions/runs/41307942577); final MCP tests/package: [41308549783](https://github.com/alberti1492/tapir-mcp-extended/actions/runs/41308549783). Final package documentation includes the Mac prototype clarification and its source; all tested Windows native/Python code is unchanged.

On the Mac,99.0 is installed on disk with the original1.9.0 backup, and MCP99.0 is configured. **Save/restart Archicad yourself, then restart Codex to activate both.** The agent has not closed/restarted Archicad or modified model geometry. Native99.0 live model tests remain pending; a Library Manager modal blocked fresh API checks. The Components prototype's existing unique/edit/explode/CMD+K failures remain unresolved.

# Tapir 99.0 + MCP 99.0.0

Custom fork of upstream main **dd339fcc8a1d2439a6c10fe1d95bd7f7090a7fc2** (31 October 2026) with our native extensions retained. Native build ID **99.0-20261101.1**.

**Use build-inputs.zip or the packaged 99.0 downloads, not the inherited loose 1.8.0 directories in this build branch.** The source archive includes native source, the full MCP, locked dependencies, build/setup scripts, provenance and START-HERE.md.

[Windows/Codex handoff](WINDOWS-CODEX-HANDOFF.md). [Windows workflow](https://github.com/alberti1492/tapir-mcp-extended/actions/workflows/windows99.yml).

- 576 native Tapir commands +54 official wrappers +1 prepared batch dispatcher =631 searchable dispatch keys.
- Bulk schema lookup, ordered batches, background jobs, images and paging; shared per-port OS locks across compatible MCP processes; a cached native-build guard; retained Zone quantity verification.
- Batch input is validated upfront. Batches are sequential and **not atomic**; completed native steps remain committed on failure. Never replay uncertain writes.
- The existing Mac-only Components prototype is retained unchanged on Mac; its known issues remain unresolved. Windows has no Components UI.
- Windows live model testing is separate from native compilation and automated tests. Source/catalog presence does not prove all commands are available in AC29.

No scripts in this package start/restart Archicad, send/receive Teamwork or include user project data/configuration. Follow START-HERE.md after extraction. Keep the old add-on/configuration for rollback.
