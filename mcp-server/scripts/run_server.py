"""Start the extended MCP; never launches or restarts Archicad."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'src'))
from tapir_archicad_mcp.launcher import main
if __name__ == '__main__':
    main()
