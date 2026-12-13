#!/usr/bin/env python3
"""Verify copy/update/removal on build, then restore the source exactly."""
from pathlib import Path
import subprocess
import sys
root=Path(__file__).resolve().parents[1]
build=Path(sys.argv[1]).resolve()
source=root/'plasma/contents/ui/main.qml'
original=source.read_bytes()
import json
version=json.loads((build/'distribution.json').read_text())['version'].replace('.', '_')
def staged(data):return data.replace(b'"AsciiGenesis"', ('"AsciiWallpaper_'+version+'"').encode())
probe=root/'plasma/contents/ui/incremental-probe.txt'
if probe.exists():raise RuntimeError('probe already exists')
try:
    source.write_bytes(original+b'\n// incremental package verification\n')
    probe.write_text('probe')
    subprocess.run(['cmake','--build',str(build),'--parallel','2'],check=True)
    assert (build/'plasma/contents/ui/main.qml').read_bytes()==staged(source.read_bytes())
    assert (build/'plasma/contents/ui/incremental-probe.txt').exists()
finally:
    source.write_bytes(original);probe.unlink(missing_ok=True)
    subprocess.run(['cmake','--build',str(build),'--parallel','2'],check=True)
assert not (build/'plasma/contents/ui/incremental-probe.txt').exists()
assert (build/'plasma/contents/ui/main.qml').read_bytes()==staged(original)
print('PASS: incremental package update and removal')
