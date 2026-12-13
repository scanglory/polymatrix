#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
old=${1:?Supply extracted 0.35 VST3 bundle}
plugin=${2:?Supply current VST3 bundle}
python=build/qa/venv/bin/python
clang++ -std=c++20 -Wall -Wextra -Werror -O2 -fsanitize=address,undefined mirror_test.cpp -o build/mirror-test
build/mirror-test
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" sequence-seeds
"$python" test_input_channel.py "$plugin"
"$python" test_mirror_host.py "$plugin"
"$python" test_mirror_legacy.py "$old" "$plugin"
"$python" test_overlap_host.py "$plugin"
"$python" test_utility_legacy.py "$old" "$plugin"
"$python" mirror_beat.py "$plugin"
"$python" test_mirror_pack.py "$plugin"
