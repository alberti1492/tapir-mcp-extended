"""Compile/run pure binding tests against a configured macOS DevKit build.

Usage: python3 tools/test_native_bindings.py /path/to/cmake-build
These tests do not launch Archicad or change any project.
"""
import json
import platform
import shlex
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
build = Path(sys.argv[1]).resolve()
commands = json.loads((build / 'compile_commands.json').read_text())
entry = next(e for e in commands if e['file'].endswith('NativeElementCommands.cpp'))
args = shlex.split(entry['command'])
source = root / 'archicad-addon/Test/native_bindings_test.cpp'
result = build / 'native_bindings_test'
# Reuse the actual build's compiler, SDK, includes and warning settings; only
# remove its output/compile mode and use the host's architecture for execution.
filtered = []
i = 0
while i < len(args):
    if args[i] in ('-o', '-arch'):
        i += 2
    elif args[i] == '-c':
        i += 2
    else:
        filtered.append(args[i]); i += 1
framework = next(a[2:] for a in args if a.startswith('-F') and 'DevKit' in a or a.startswith('-F') and 'devkit' in a)
filtered += ['-arch', platform.machine(), str(source), '-framework', 'GSRoot', '-Wl,-rpath,' + framework, '-o', str(result)]
subprocess.run(filtered, cwd=entry['directory'], check=True)
subprocess.run([str(result)], check=True)
