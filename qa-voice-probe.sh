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
