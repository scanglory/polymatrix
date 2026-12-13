#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
plugin=${1:?Pass the current Bentriarch.vst3 path}
python=build/qa/venv/bin/python
clang++ -std=c++20 -Wall -Wextra -Werror -O2 -fsanitize=address,undefined sequence_modes_test.cpp -o build/seq-modes
build/seq-modes
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" sequence-seeds
"$python" test_sequence_modes.py "$plugin"
"$python" resume_beat.py "$plugin"
"$python" test_resume_pack.py "$plugin"
