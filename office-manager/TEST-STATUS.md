# Release 99.0.8 checks

- Configuration fixtures: Codex/Claude, preservation, backups, repeated setup, malformed JSON, symlinks and version parsing passed.
- Rejection of an untrusted update identity passed.
- App executable loads on Apple Silicon and Intel/Rosetta.
- Bundled Node starts on both architectures; SQLite native module passes an in-memory query.
- Photoshop MCP: initialization and tools/list passed, 128 tools.
- InDesign MCP with owned bridge: initialization and tools/list passed, 197 tools.
- Setup app GUI choices and guidance inspected without writing current user MCP configuration.
- Native/MCP payload unchanged from tested 99.0.7: 848 native commands, 260 MCP regression tests passed in that release.
- Full new standard-user installation, client UI reconnection and document operations remain pilot checks.

- Apple notarization Accepted; ticket stapled and validated; Gatekeeper accepted the final package.
- Update rejection tests passed for untrusted origin, wrong checksum, wrong signer, Gatekeeper rejection and package-version mismatch; the successful verified-package path also passed.

## Icon release 99.0.9

Added a white Boltshauser Architekten circular seal with outlined Eurostile LT Pro Bold Extended lettering and AI in the centre. ICNS covers Finder/Dock sizes; app metadata points to the icon resource. The font file is not distributed. Both app architectures, package icon resource, configuration and update-security fixtures are checked for this release. Tapir, Archicad MCP and Adobe server versions are unchanged.
