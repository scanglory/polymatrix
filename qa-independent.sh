#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
plugin=${1:?Pass a built VST3}
scratch=$(mktemp -d build/qa/sequence.XXXXXX)
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined independent_test.cpp -o "$scratch/sequence-test"
"$scratch/sequence-test" | tee "$scratch/native.log"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" sequence-seeds | tee "$scratch/seeds.log"
build/qa/venv/bin/python test_independent_host.py "$plugin" | tee "$scratch/host.log"
{
  grep -E '^(Found Bentriarch|Trace |Underpass |Afterglow )' "$scratch/seeds.log"
  cat "$scratch/native.log" "$scratch/host.log"
} >evidence/independent-sequence.txt
