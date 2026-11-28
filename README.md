# Tapir Extended and Office MCP Setup

Custom Tapir for Archicad 29, the matched Archicad MCP, and a macOS setup/update app for Codex and Claude Code. Optional Photoshop and InDesign MCP connections are included in the office installer.

## Install on a Mac

Download the latest **Office MCP Setup** package from [Releases](https://github.com/alberti1492/tapir-mcp-extended/releases). Open the signed/notarized `.pkg` and approve macOS Installer. Customize whether to install the Archicad 29 add-on. The setup app opens afterward: select Codex and/or Claude Code, select connections, and click **Connect selected tools**.

Restart your AI client after setup. Save and restart Archicad after a Tapir update. Open Adobe applications before using their connectors and allow macOS Automation when prompted. The app provides read-only connection-test prompts and daily update notifications. Python and Node are bundled; no terminal commands are needed.

## Updates

The app reads the public GitHub Releases API and the `office-update.json` asset. It installs only matched office packages with the pinned Developer ID team, a matching SHA-256 checksum, matching package version and Gatekeeper approval. Upstream Tapir/MCP/Adobe release checks are informational: upstream changes must be integrated and tested before becoming an office update. No upstream replacement of the custom fork occurs automatically.

## Versions

Setup app/installer: 99.0.9. Custom native Tapir: 99.0, exact build 99.0-20261126.1, based on Tapir 2.0.1. Matched MCP: 99.0.7 based on upstream v0.7.1. The catalog contains 848 unique native command names including 17 retained custom contracts. CPU support: Apple Silicon and Intel. macOS 13.5+ for the setup app/runtimes; Archicad and Adobe have their own OS requirements.

## Source and third parties

- `archicad-addon/`: extended native source; Graphisoft DevKit must be obtained separately.
- `mac-components/`: retained Mac Components prototype with existing limitations.
- `mcp-server/`: matched MCP, batch/build/zone safeguards and compatible schemas.
- `office-manager/`: setup app, client configuration and signed-update checks.
- Photoshop: https://github.com/alisaitteke/photoshop-mcp
- InDesign: https://github.com/nutriandrea/adobe-indesign-mcp

Upstream licenses are retained. Adobe and Archicad applications and AI client subscriptions are not included. The Photoshop connection uses its MCP server; the standalone Photoshop chat UI is outside this package. Claude Code must be a local Code session, not a cloud session. Ordinary Claude Chat / ChatGPT connector setup is separate.

## Validation limits

The prior native/MCP release passed 260 MCP tests and native schema tests. The manager release has its own configuration, update-validation and bundled-runtime checks. New standard-account Mac installation and actual Adobe/Archicad document operations require an office pilot; protocol discovery alone does not prove model/document editing.
