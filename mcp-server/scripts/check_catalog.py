"""Offline schema check for CI; never accesses Archicad."""
import argparse
import json
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'src'))
from tapir_archicad_mcp.launcher import check_catalog
args=argparse.ArgumentParser();args.add_argument('--output',type=Path);options=args.parse_args()
result=check_catalog()
if options.output:options.output.write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
