# Existing Mac Components prototype

Retained unchanged from the1.9.0 host. Known unique/edit/explode/CMD+K issues remain; do not claim them fixed. Windows has no native UI implementation.

Reproduce the Mac source: `python mac-components/scripts/prepare_tapir_host.py --tapir archicad-addon --output build/host-source`, then configure/build that source with the AC29 Mac DevKit and CMake. Source-independent Tapir command schemas still live under archicad-addon/Sources. ViewportComponents uses its own command namespace.
