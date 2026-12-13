#!/bin/bash
# Validate the capture method on an extracted Bentriarch VST3.
set -euo pipefail
cd "$(dirname "$0")"
plugin=${1:?Pass the extracted Bentriarch.vst3 path}
python=build/qa/venv/bin/python
mkdir -p build/mixer-taps evidence
cmake --build build --config Release --target PluginCheck -j 6 >build/mixer-taps/compile.log 2>&1
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" mixer-taps | tee build/mixer-taps/host.log
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" early-taps | tee build/mixer-taps/early.log
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" curve-taps | tee build/mixer-taps/curve.log
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" stack-taps | tee build/mixer-taps/stack.log
"$python" test_mixer_profile.py "$plugin" | tee build/mixer-taps/profile.log
"$python" test_stack_mixer.py "$plugin" | tee build/mixer-taps/stack-results.log
{
  shasum -a 256 "$plugin/Contents/MacOS/Bentriarch" | cut -d ' ' -f 1
  cat build/mixer-taps/{profile,stack-results}.log
} >evidence/mixer-stacks.txt
"$python" test_taper_taps.py | tee build/mixer-taps/early-results.log
"$python" prepare_mixer_taps.py
"$python" test_mixer_capture.py >build/mixer-taps/capture.log
"$python" test_fit_mixer.py >build/mixer-taps/fit.log
"$python" test_mixer_validation.py | tee build/mixer-taps/results.log
{
  echo "Bentriarch VST3 software control only"
  shasum -a 256 "$plugin/Contents/MacOS/Bentriarch" | cut -d ' ' -f 1
  cat build/mixer-taps/{host,capture,fit,results}.log
} >evidence/mixer-validation.txt
