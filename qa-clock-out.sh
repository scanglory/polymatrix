#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
previous=${1:?Pass 0.36 VST3 bundle}
plugin=${2:?Pass current VST3 bundle}
python=build/qa/venv/bin/python
for test in clock_out_test pulse_clock_test sequence_modes_test mirror_test; do
  clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined "$test.cpp" -o "build/out-$test"
  "build/out-$test"
done
for check in clock-out pulse-clock sequence-seeds; do
  build/PluginCheck_artefacts/Release/PluginCheck "$plugin" "$check"
done
"$python" test_sequence_modes.py "$plugin"
"$python" test_utility_legacy.py "$previous" "$plugin"
"$python" grid_beat.py "$plugin"
"$python" test_grid_pack.py "$plugin"
