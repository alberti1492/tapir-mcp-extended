# Tapir MCP Extended — 1.8.0

Private cross-platform source distribution of the extended Tapir add-on and its matching Archicad MCP server. This is a local development version, **not an official upstream Tapir release**.

- **Add-on:** `archicad-addon/`, build ID `1.8.0-zone-fix-20261017.2`.
- **MCP server:** `mcp-server/`, including 316 Tapir command schemas, command search, batch workflow instructions and native Zone quantity verification after Archicad becomes idle.
- **Windows:** automatic AC29 and AC30 x64 builds in [Actions](https://github.com/alberti1492/tapir-mcp-extended/actions); see [Windows installation](docs/WINDOWS.md).
- **macOS:** build from the same source; see [Mac setup](docs/MACOS.md).

The extension covers native settings/geometry for curtain walls, railings, stairs and other elements; profile and beam/column segment controls; GDL library authoring; saved-view Design Options; and Zone authoring. Coverage has limits: **all Archicad UI settings are not exposed**. See [capability matrix](development/API-MATRIX.md), [authoring support](development/AUTHORING-1.8.0.md), and [validation/limitations](development/VALIDATION-1.8.0.json).

## Download Windows builds

**[Download the complete Windows test kit](packages/windows/Tapir_MCP_1.8.0_Windows_Testkit.zip)** from the repository (use **Download raw** on the file page). It includes AC29/AC30 x64 add-ons, the full MCP server, locked dependencies, setup script and START-HERE instructions. Extract the entire ZIP first. This committed copy remains available independently of Actions artifact retention.

Windows compilation and MCP tests passed on 20 October 2026. [Checksums and evidence](development/WINDOWS-VALIDATION.json). **Live Windows Archicad modelling has not been tested.**

Open **Actions → Windows add-on and MCP → latest successful run → Artifacts**. Download the add-on matching your Archicad major version. Extract the artifact and the contained add-on ZIP, then install the `.apx` through Archicad's Add-On Manager. The MCP wheel is platform-independent Python; `scripts/setup-windows.ps1` installs it from the checkout with locked dependencies.

GitHub Actions must be enabled on this private repository. If no successful run exists, a Windows binary has **not** yet been produced. A successful compile is separate from live testing inside Windows Archicad.

## Validation status

The original `.2` source was compiled for AC29/AC30 on Mac (211 native checks per SDK, 24 schema tests). Targeted AC29 Mac live regression and the attached MCP connection passed, including 14/17 m² Zone edits, 10/20% reductions, fixed height, GDL height names and saved views. These historical results do not certify Windows runtime behaviour. Current portable-source and Windows CI results are tracked separately in Actions and [portability validation](development/PORTABILITY.md).

## Source and licensing

Tapir derives from [ENZYME-APD/tapir-archicad-automation](https://github.com/ENZYME-APD/tapir-archicad-automation) at commit `1a48a26ddd7d526a1e171f6a070f507fa5be47e4`. The MCP server derives from [lgradisar/archicad-mcp](https://github.com/lgradisar/archicad-mcp). Both MIT notices are retained in [LICENSE](LICENSE) and [mcp-server/LICENSE](mcp-server/LICENSE). See [PROVENANCE.json](PROVENANCE.json).

Project models, private test archives, Graphisoft SDK downloads, local environments, credentials and unrelated release/bot workflows are excluded. SDKs are obtained from Graphisoft by the build workflow and are subject to Graphisoft's own licence.
