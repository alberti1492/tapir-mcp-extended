# Office MCP release procedure

The public GitHub repository carries source; signed/notarized binaries are GitHub Release assets. Never commit signing keys, credentials, Graphisoft DevKits or local user configuration.

A release is a matched office package. Do not replace native Tapir or Archicad MCP independently in the update channel. Integrate upstream source, regenerate schemas, retain custom/legacy interfaces, compile and test first. New upstream releases shown by the manager are informational.

Build inputs for this release: Office manager 99.0.8; native Tapir 99.0-20261126.1; MCP 99.0.7; Photoshop MCP 1.7.38; InDesign MCP 1.6.1; Node 24.21.0. npm dependencies are pinned in adobe-package-lock.json. The runtime package omits Photoshop's separate standalone chat SDK/CLI; its MCP mode is retained.

1. Stage the signed Python/Tapir payload from the preceding matched release. Obtain official Node tarballs for both Mac architectures and verify SHASUMS256.txt. Obtain the matching SQLite prebuilds for both architectures.
2. Build OfficeMCP.swift for arm64 and x86_64, then run prepare_package.py. Build in a dedicated staging directory, not an installed runtime. Test configuration under temporary profiles and verify no unrelated settings are lost.
3. Sign new Mach-O files and the app with Developer ID Application. Use build_signed.py to build an Installer product signed with Developer ID Installer. Both identities must include their private keys in the publisher's own macOS account; never export them into this repository.
4. Run verify_package.py, test_manager.py, native/MCP checks and server protocol checks. Test a real standard-user setup and Adobe operations on a pilot Mac before broad rollout. A protocol handshake is not proof of document editing.
5. Submit the complete .pkg with notarytool using the publisher's saved profile. Wait for Accepted, staple, validate and assess Gatekeeper. Staple a separately notarized app if publishing it independently; this channel distributes the app through the package.
6. Publish a stable release tagged `office-X.Y.Z`. Its `office-update.json` must have schemaVersion=1, version=X.Y.Z, teamId=85NFHB6JMH, nativeBuild, components, packageURL and SHA-256 of the STAPLED .pkg. Keep the current/latest release a matched office release with this feed. Upload the .pkg and colleague ZIP before publishing the feed/release. Exclude incomplete releases with GitHub's draft flag.
7. Verify anonymous access to the manifest and assets. The manager verifies manifest/tag identity, checksum, pinned Installer identity, Gatekeeper and the signed package's own version. Test rejection paths too. Keep the previous signed release available for recovery.

The updater uses no GitHub token and stores no administrator password. Administrator approval is requested only by macOS Installer; Adobe Automation consent remains under macOS/user control. The daily LaunchAgent belongs to the logged-in colleague and runs only in that account's login session.
