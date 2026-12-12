#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p evidence
cmake --build build --config Release --target SoundLab -j 6 > evidence/build.log 2>&1
bin=build/SoundLab_artefacts/Release/SoundLab
file "$bin"
"$bin" --render
shasum -a 256 evidence/*.wav > evidence/hashes.txt
"$bin" --render
shasum -a 256 -c evidence/hashes.txt > evidence/repeat.log
"$bin" --preview > evidence/device.log
.venv/bin/python analyze.py > evidence/transients.txt
"$bin" --midi-test > evidence/midi.txt
.venv/bin/python test_compare.py > evidence/comparison-test.txt
