"""Source-checkout wrapper for the portable package launcher."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from archicad_mcp.launcher import available_catalogs, choose_catalog, configure_catalog, version_key, main

if __name__ == "__main__":
    main()
