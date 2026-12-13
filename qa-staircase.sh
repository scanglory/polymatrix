#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
previous=${1:?Pass the extracted 0.63 VST3 next to Factory sounds}
plugin=${2:?Pass the extracted current VST3 next to Staircase}
python=build/qa/venv/bin/python
for test in staircase signal dsp_audit sequence_modes gate_route clock_out utility_links pulse_clock independent modulation_range; do
  clang++ -std=c++20 -O2 -fsanitize=address,undefined "${test}_test.cpp" -o "build/stair-$test"
  "build/stair-$test"
done
for mode in clock-out pulse-clock sequence-seeds midi-clock; do
  build/PluginCheck_artefacts/Release/PluginCheck "$plugin" "$mode"
done
for test in staircase_host clock_routes wheel_matrix; do
  "$python" "test_$test.py" "$plugin"
done
"$python" test_utility_legacy.py "$previous" "$plugin"
"$python" staircase_beat.py "$plugin"
"$python" test_ripple_pack.py "$plugin" Staircase
