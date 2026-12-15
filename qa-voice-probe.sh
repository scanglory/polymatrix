#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
plugin=${1:?Pass the extracted Apple Silicon VST3}
scratch=$(mktemp -d build/qa/probe.XXXXXX)
python=build/qa/venv/bin/python
"$python" test_voice_probe.py "$plugin" "$scratch/captures" | tee "$scratch/test.log"
for mode in Four Duo; do
  "$python" identify_voices.py "$mode" "$scratch/captures/$mode-48000-variation.wav" "$scratch/$mode"
  cp "$scratch/$mode/windows.csv" "evidence/probe-$mode.csv"
  cp "$scratch/captures/$mode-48000/listen.html" "build/Probe-$mode.html"
done
cp "$scratch/test.log" evidence/voice-probe.txt
"$python" test_rotation_probe.py "$plugin" "$scratch/rotation" | tee "$scratch/rotation.log"
"$python" identify_voices.py Rotation "$scratch/rotation/rotation-48000.wav" "$scratch/rotation-analysis"
cp "$scratch/rotation-analysis/windows.csv" evidence/probe-Rotation.csv
cp "$scratch/rotation/48000/listen.html" build/Probe-Rotation.html
cp "$scratch/rotation.log" evidence/rotation-probe.txt
