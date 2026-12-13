#!/bin/bash
# Independent host validation. The SDK, pluginval and Python environment are
# local testing tools, not plugin dependencies or files in the release ZIP.
set -euo pipefail
cd "$(dirname "$0")"
qa="$PWD/build/qa"
mkdir -p "$qa" evidence
pv="$qa/pluginval.app/Contents/MacOS/pluginval"
validator="$qa/sdk-out/bin/Release/validator"
python="$qa/venv/bin/python"
if [[ ${1:-} == --setup ]]; then
  curl -fLsS https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_macOS.zip -o "$qa/pv.zip"
  echo "3c4c533bda0c5059eea3ddaea752d757ee2025041f0f47e6bcb0e87f6082b29f  $qa/pv.zip" | shasum -a 256 -c -
  ditto -x -k "$qa/pv.zip" "$qa"
  codesign --verify --strict --deep "$qa/pluginval.app"
  revision=3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96
  if [[ ! -d "$qa/sdk" ]]; then
    git init "$qa/sdk"
    git -C "$qa/sdk" remote add origin https://github.com/steinbergmedia/vst3sdk.git
    git -C "$qa/sdk" fetch --depth 1 origin "$revision"
    git -C "$qa/sdk" checkout --detach FETCH_HEAD
  fi
  test "$(git -C "$qa/sdk" rev-parse HEAD)" = "$revision"
  git -C "$qa/sdk" submodule update --init --depth 1 --jobs 5 base cmake pluginterfaces public.sdk
  cmake -S "$qa/sdk" -B "$qa/sdk-out" -DSMTG_ENABLE_VSTGUI_SUPPORT=OFF -DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF -DSMTG_ENABLE_VST3_HOSTING_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
  cmake --build "$qa/sdk-out" --target validator -j 6
  if [[ ! -x "$python" ]]; then uv venv "$qa/venv" --python 3.10; fi
  uv pip install --python "$python" --only-binary :all: pedalboard==0.9.26 mido==1.3.3 scipy==1.15.3 numpy==2.2.6
  exit 0
fi
zip=${1:?Supply a Bentriarch Apple Silicon ZIP or --setup}
scratch=$(mktemp -d "$qa/check.XXXXXX")
echo "Test logs in $scratch"
ditto -x -k "$zip" "$scratch"
plugin="$scratch/$(basename "$zip" .zip)/Bentriarch.vst3"
codesign --verify --strict --deep "$plugin"
"$validator" "$plugin" > "$scratch/steinberg.log" 2>&1
grep 'tests passed, 0 tests failed' "$scratch/steinberg.log"
"$pv" --strictness-level 10 --random-seed 1742 --timeout-ms 120000 --block-sizes 32,64,127,128,256,512,1024 --vst3validator "$validator" "$plugin" > "$scratch/pluginval.log" 2>&1
grep '^SUCCESS' "$scratch/pluginval.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined filter_switch_test.cpp -o "$scratch/filter-switch"
"$scratch/filter-switch" | tee "$scratch/filter-switch.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined stage_test.cpp -o "$scratch/stage-test"
"$scratch/stage-test" | tee "$scratch/stage-test.log"
clang++ -std=c++20 -O3 -Wall -Wextra -Werror ladder_response.cpp -o "$scratch/ladder-response"
"$scratch/ladder-response" > "$scratch/ladder-response.csv"
cmp "$scratch/ladder-response.csv" evidence/ladder-response.csv
"$python" test_filter_switch.py "$plugin" | tee -a "$scratch/filter-switch.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined drift_test.cpp -o "$scratch/drift-test"
"$scratch/drift-test" | tee evidence/drift-engine.txt
clang++ -std=c++20 -O1 -fsanitize=address,undefined tuning_test.cpp -o "$scratch/tuning_test"
"$scratch/tuning_test" | tee "$scratch/tuning-engine.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined pulse_clock_test.cpp -o "$scratch/pulse_clock_test"
"$scratch/pulse_clock_test" | tee evidence/pulse-clock.txt
cmake --build build --config Release --target PluginCheck -j 6 >"$scratch/clock-compile.log" 2>&1
for mode in deep-tone mix-tone slow-delay sequence-seeds tuning waves mixer-dc midi-clock panel-cc programs midi-out clock-out; do
  build/PluginCheck_artefacts/Release/PluginCheck "$plugin" "$mode" | tee "$scratch/$mode.log"
done
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined tie_test.cpp -o "$scratch/tie-test"
"$scratch/tie-test" | tee "$scratch/tie-engine.log"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" atlanta >"$scratch/tie-stems.log"
"$python" atlanta_mix.py >>"$scratch/tie-stems.log"
"$python" -W error trill.py "$plugin" | tee "$scratch/trill.log"
cp "$scratch/trill.log" evidence/trill.txt
"$python" playing_defaults.py "$plugin" | tee "$scratch/playing-export.log"
"$python" test_playing_defaults.py "$plugin" | tee "$scratch/playing-host.log"
{
  shasum -a 256 "$plugin/Contents/MacOS/Bentriarch" | cut -d ' ' -f 1
  cat "$scratch/playing-export.log" "$scratch/playing-host.log"
} >evidence/playing-defaults.txt
clang++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -O2 gate_route_test.cpp -o "$scratch/gate-test"
"$scratch/gate-test" | tee "$scratch/gate-engine.log"
"$python" test_gate_routes.py "$plugin" | tee "$scratch/gate-host.log"
"$python" gate_beat.py "$plugin" | tee "$scratch/gate-audio.log"
"$python" tie_beat.py "$plugin" | tee "$scratch/tie-audio.log"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" pulse-clock | tee "$scratch/pulse-clock.log"
grep -E '^(Clock menu|Found Bentriarch|[0-9]+ Hz 24 PPQN)' "$scratch/pulse-clock.log" >evidence/pulse-clock-host.txt
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined clock_route_test.cpp -o "$scratch/clock-route"
"$scratch/clock-route" | tee "$scratch/clock-route-engine.log"
"$python" test_clock_routes.py "$plugin" | tee "$scratch/clock-route-host.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined deep_tone_test.cpp -o "$scratch/deep-tone-test"
"$scratch/deep-tone-test" | tee "$scratch/deep-engine.log"
"$python" test_mixer_morph.py "$plugin" | tee "$scratch/morph-host.log"
"$python" deep_tone_beat.py --mixer | tee "$scratch/morph-audio.log"
"$python" test_deep_tone.py "$plugin" | tee "$scratch/deep-host.log"
"$python" test_clock_state.py "$plugin" | tee "$scratch/clock-state.log"
"$python" test_panel_receive.py "$plugin" | tee "$scratch/panel-receive.log"
python3 reference_clips.py
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined repeat_mode_test.cpp -o "$scratch/repeat_mode"
"$scratch/repeat_mode" | tee "$scratch/repeat-mode.log"
"$python" test_reset_host.py "$plugin" | tee "$scratch/reset-host.log"
"$python" test_reset_migration.py "$plugin" | tee "$scratch/reset-migration.log"
clang++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -O1 chord_release_test.cpp -o "$scratch/chord_release"
"$scratch/chord_release" | tee "$scratch/chord-engine.log"
clang++ -std=c++20 -O2 -fsanitize=address,undefined live_assignment_test.cpp -o "$scratch/live-assignment"
"$scratch/live-assignment" | tee "$scratch/live-engine.log"
"$python" test_live_assignment.py "$plugin" | tee "$scratch/live-host.log"
"$python" test_chord_release.py "$plugin" | tee "$scratch/chord-release.log"
"$python" test_pedal_reset.py "$plugin" | tee "$scratch/pedal-reset.log"
"$python" chord_probe.py "$scratch/lift" --software "$plugin" | tee "$scratch/chord-probe.log"
bash qa-voice-probe.sh "$plugin"
"$python" voice_capture.py --extended "$scratch/voices" --plugin "$plugin" --out "$scratch/voices.csv" | tee "$scratch/voices.log"
"$python" test_release_windows.py
"$python" release_windows.py --extended "$scratch/voices" "$scratch/releases.csv" --check | tee "$scratch/releases.log"
cp "$scratch/releases.csv" evidence/release-windows.csv
"$python" test_voice_cases.py "$scratch/voices" | tee evidence/voice-negative.txt
"$python" test_overlap_host.py "$plugin" | tee evidence/overlap-host.txt
"$python" test_performance_host.py "$plugin" | tee "$scratch/performance.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined delay_test.cpp -o "$scratch/delay-test"
"$scratch/delay-test" | tee "$scratch/delay-engine.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined bucket_test.cpp -o "$scratch/bucket-test"
"$scratch/bucket-test" | tee "$scratch/bucket-engine.log"
"$python" test_bucket_host.py "$plugin" | tee "$scratch/bucket-host.log"
"$python" test_repeat_abx.py "$plugin" | tee "$scratch/repeat-reference.log"
"$python" test_delay_reference.py "$plugin" | tee "$scratch/bucket-ref.log"
"$python" test_delay_tap.py "$plugin" | tee "$scratch/delay-tap.log"
"$python" test_delay_host.py "$plugin" | tee "$scratch/delay.log"
cp "$scratch/delay.log" evidence/delay-host.txt
"$python" test_signal_host.py "$plugin" | tee "$scratch/signals.log"
cp "$scratch/signals.log" evidence/signal-host.txt
"$python" test_width_host.py "$plugin" | tee "$scratch/width.log"
cp "$scratch/width.log" evidence/width-host.txt
"$python" test_patchbook_host.py "$plugin" | tee "$scratch/patchbook.log"
cp "$scratch/patchbook.log" evidence/patchbook-host.txt
"$python" test_factory_host.py "$plugin" | tee "$scratch/factory.log"
if [[ -d "$(dirname "$plugin")/First session" ]]; then
  "$python" test_first_session.py "$plugin" | tee "$scratch/first-session.log"
fi
cp "$scratch/factory.log" evidence/factory-host.txt
cp "$scratch/voices.csv" evidence/voice-windows.csv
{
  shasum -a 256 "$zip"
  echo "Steinberg VST3 SDK $(git -C "$qa/sdk" rev-parse HEAD)"
  grep 'tests passed' "$scratch/steinberg.log"
  echo 'Tracktion pluginval 1.0.4'
  grep -E '^(Random seed|Strictness level|Bentriarch:|SUCCESS)' "$scratch/pluginval.log"
  echo 'Spotify Pedalboard 0.9.26, 48 kHz solo renders'
  tail -1 "$scratch/voices.log"
  cat "$scratch/releases.log"
  cat "$scratch/performance.log"
} >evidence/independent-hosts.txt
"$python" test_mixer_sweep.py "$plugin" | tee "$scratch/mixer-sweep.log"
cp build/mixer-sweep/software.csv evidence/mixer-sweep.csv
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined mixer_dc_test.cpp -o "$scratch/mixer_dc_test"
"$scratch/mixer_dc_test" | tee "$scratch/mixer-dc-engine.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined resonance_test.cpp -o "$scratch/resonance_test"
"$scratch/resonance_test" | tee "$scratch/resonance-engine.log"
"$python" test_resonance_host.py "$plugin" | tee "$scratch/resonance-host.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined wave_patch_test.cpp -o "$scratch/wave_test"
"$scratch/wave_test" | tee "$scratch/wave-engine.log"
"$python" test_wave_host.py "$plugin" | tee "$scratch/wave-host.log"
"$python" test_bias_host.py "$plugin" | tee "$scratch/mixer-dc-host.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined mult_test.cpp -o "$scratch/mult-test"
"$scratch/mult-test" | tee "$scratch/mult-engine.log"
"$python" test_mult_host.py "$plugin" | tee "$scratch/mult-host.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined gate_mult_test.cpp -o "$scratch/gate-mult"
"$scratch/gate-mult" | tee "$scratch/gate-mult.log"
"$python" test_mult_triggers.py "$plugin" | tee -a "$scratch/gate-mult.log"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined timing_mult_test.cpp -o "$scratch/timing-mult"
"$scratch/timing-mult" | tee "$scratch/timing-mult.log"
"$python" test_mult_timing.py "$plugin" | tee -a "$scratch/timing-mult.log"
"$python" test_utility_audio.py "$plugin" | tee "$scratch/utility-audio.log"
cp "$scratch/utility-audio.log" evidence/utility-audio.txt
"$python" test_ring_host.py "$plugin" | tee "$scratch/ring-host.log"
cp "$scratch/ring-host.log" evidence/ring-host.txt
clang++ -std=c++20 -O2 -Wall -Wextra -Werror utility_audio_test.cpp -o "$scratch/utility_audio_test"
"$scratch/utility_audio_test" | tee evidence/utility-transitions.txt
"$python" test_anchor_host.py "$plugin" | tee "$scratch/anchor-host.log"
cp "$scratch/anchor-host.log" evidence/anchor-host.txt
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined bass_anchor_test.cpp -o "$scratch/bass_anchor_test"
"$scratch/bass_anchor_test" | tee evidence/anchor-filter.txt
"$python" test_glide_host.py "$plugin" | tee "$scratch/glide-host.log"
cp "$scratch/glide-host.log" evidence/glide-host.txt
clang++ -std=c++20 -O2 -fsanitize=address,undefined glide_test.cpp -o "$scratch/glide_test"
"$scratch/glide_test" | tee evidence/glide-engine.txt
"$python" test_glide_capture.py "$plugin" | tee evidence/glide-capture.txt
"$python" test_returns_host.py "$plugin" | tee evidence/returns-host.txt
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined return_test.cpp -o "$scratch/return_test"
"$scratch/return_test" | tee evidence/returns-loop.txt
clang++ -std=c++20 -O3 -Wall -Wextra -Werror return_switch_test.cpp -o "$scratch/return_switch_test"
"$scratch/return_switch_test" | tee evidence/returns-switch.txt
"$python" test_return_live.py "$plugin" | tee evidence/returns-live.txt
"$python" test_taper_host.py "$plugin" | tee "$scratch/taper-host.log"
"$python" test_mixer_abx.py "$plugin" | tee evidence/mixer-abx.txt
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined taper_test.cpp -o "$scratch/taper-test"
"$scratch/taper-test" | tee "$scratch/taper-bench.log"
bash qa-mixer-taps.sh "$plugin"
"$python" test_apply_mixer.py "$plugin" | tee evidence/fitted.txt
bash qa-independent.sh "$plugin"
