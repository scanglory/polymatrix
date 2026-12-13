#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
previous=${1:?Pass extracted 0.62 VST3 beside Factory sounds}
plugin=${2:?Pass current VST3}
python=build/qa/venv/bin/python
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined utility_links_test.cpp -o build/links-test
build/links-test
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" clock-out
"$python" test_utility_links.py "$plugin"
"$python" test_returns_host.py "$plugin"
"$python" test_utility_legacy.py "$previous" "$plugin"
"$python" ripple_beat.py "$plugin"
