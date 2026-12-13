#!/bin/bash
# Usage: bash qa-modulation.sh path-to-0.32.vst3 path-to-0.33.vst3 current.vst3
set -euo pipefail
cd "$(dirname "$0")"
old=${1:?Supply the original 0.32 bundle}
prior=${2:?Supply the 0.33 bundle}
plugin=${3:?Supply the current bundle}
python=build/qa/venv/bin/python
scratch=$(mktemp -d build/modulation.XXXXXX)
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined modulation_range_test.cpp -o "$scratch/ranges"
"$scratch/ranges"
"$python" test_modulation_ranges.py "$prior" "$plugin"
"$python" test_wheel_matrix.py "$plugin"
"$python" test_cutoff_link.py "$old" "$plugin"
"$python" test_utility_legacy.py "$prior" "$plugin"
"$python" bend_beat.py "$plugin"
