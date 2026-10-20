"""Start with the catalog matching the loaded Tapir version; never opens Archicad."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from run_versioned import configure_catalog

def main():
    configure_catalog()
    from archicad_mcp.server import main as start_server
    start_server()

if __name__ == "__main__":
    main()
