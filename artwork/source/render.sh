#!/bin/bash
# Renders the named parts into a folder. Usage: render.sh <folder> <part>...
set -euo pipefail
cd "$(dirname "$0")"
out="$1"; shift
for part in "$@"; do
  /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P parts.py -- "$part" "$out" > "$out/$part.log" 2>&1
  grep -E "Traceback|Error" "$out/$part.log" || true
done
