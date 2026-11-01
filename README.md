# Version 99.0 packages ready

- **[Mac AC29 add-on ZIP](packages/mac/Tapir_99.0_AC29_Mac.zip)** — choose Download raw. Universal Intel/Apple Silicon, signature checked.
- **[Complete Windows AC29 add-on + MCP kit](packages/windows/Tapir_99.0_AC29_Windows_MCP_20261101.zip)** — choose Download raw, extract fully, follow START-HERE.md.
- [Source and Windows Codex handoff](WINDOWS-CODEX-HANDOFF.md); build-inputs.zip contains the updated MCP and matching native source.

Mac and Windows native compilation passed. **190 MCP tests passed on both platforms; 24 native contract tests plus29 subtests passed.** [Mac evidence](development/TAPIR99-MAC-VALIDATION.json), [Windows evidence](development/TAPIR99-WINDOWS-VALIDATION.json), [checksums](RELEASE-99-SHA256.json).

The final Windows MCP package passed [run41308549783](https://github.com/alberti1492/tapir-mcp-extended/actions/runs/41308549783); its native binary came from [run41307942577](https://github.com/alberti1492/tapir-mcp-extended/actions/runs/41307942577) only after all606 native source files were verified byte-identical. This avoids compiling unchanged C++ again while testing the final MCP.

On the Mac, the99.0 bundle is installed on disk with a backup; MCP99.0 is configured. **Save and restart Archicad yourself, then restart Codex to activate both.** No Archicad instance was closed/restarted by the agent. The previous1.9.0 remains in memory until reload. Version99.0 live model verification is pending; the Library Manager modal blocked fresh native checks. Components prototype is excluded and remains unresolved.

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
