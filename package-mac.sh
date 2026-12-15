#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
name=Bentriarch-0.77.0-Apple-Silicon
stage=$(mktemp -d build/package.XXXXXX)
folder="$stage/$name"
mkdir "$folder"
plugin="$folder/Bentriarch.vst3"
source_plugin="${PLUGIN_BUILD:-build-universal}/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3"
for source in artwork/Dial.png artwork/Socket.png artwork/Plugs.png artwork/Finish.png SoundHelp.h artwork/Lens0.png artwork/Lens1.png artwork/Lens2.png artwork/Lens3.png artwork/Wheel.png artwork/Ivory.png artwork/Ebony.png artwork/Fader.png Controls.h UtilityAudio.h WavePatch.h ClockOutput.h InstrumentPanel.h Modulation.h PatchPanel.h Arpeggiator.h ArpPanel.h Sequence.h MidiBridge.h MidiNoteOut.h TonePair.h RackPanel.h SoundStrip.h CVPanel.h FlowPanel.h DelayClock.h ControlVoltage.h OscillatorDrift.h MixerModel.h MixPanel.h Filter.h Engine.h Plugin.cpp FactorySounds.h StereoDelay.h BucketDelay.h; do
  if [[ "$source" -nt "$source_plugin/Contents/MacOS/Bentriarch" ]]; then
    echo "Rebuild the plugin after changes to $source" >&2
    exit 1
  fi
done
ditto "$source_plugin" "$plugin"
binary="$plugin/Contents/MacOS/Bentriarch"
[[ $(/usr/libexec/PlistBuddy -c "Print :CFBundleShortVersionString" "$plugin/Contents/Info.plist") == 0.77.0 ]] || { echo "Rebuild the 0.77.0 plugin before packaging" >&2; exit 1; }
if [[ $(lipo -archs "$binary") != arm64 ]]; then
  lipo "$binary" -thin arm64 -output "$stage/thin"
  mv "$stage/thin" "$binary"
fi
codesign --force --sign - "$plugin"
build/qa/venv/bin/python test_clock_state.py "$plugin"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" demo > "$stage/render.log"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" trap > "$stage/trap.log"
.venv/bin/python trap_mix.py >> "$stage/trap.log"
cp "$stage/trap.log" evidence/trap.txt
cp "build/trap/Night Shift.wav" "build/trap/Sync comparison.wav" "$folder/"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" atlanta > "$stage/atlanta.log"
.venv/bin/python atlanta_mix.py >> "$stage/atlanta.log"
cp "$stage/atlanta.log" evidence/atlanta.txt
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" alloy > "$stage/alloy.log"
.venv/bin/python alloy_compare.py >> "$stage/alloy.log"
.venv/bin/python blind_test.py build/Glass-solo.wav build/Glass-Alloy-solo.wav build/Alloy-ABX.html >> "$stage/alloy.log"
cp "$stage/alloy.log" evidence/alloy.txt
cp build/Glass-Alloy.wav build/Alloy-ABX.html "$folder/"
.venv/bin/python alloy_beat.py > "$stage/alloy-beat.log"
.venv/bin/python blind_test.py build/Glass-beat.wav build/Glass-Alloy-beat.wav build/Alloy-Beat-ABX.html >> "$stage/alloy-beat.log"
cp "$stage/alloy-beat.log" evidence/alloy-beat.txt
cp build/Alloy-Beat.wav build/Alloy-Beat-ABX.html "$folder/"
.venv/bin/python external_compare.py input
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" external > "$stage/external.log"
.venv/bin/python external_compare.py output >> "$stage/external.log"
cp "$stage/external.log" evidence/external.txt
cp build/External-Drums.wav "$folder/"
clang++ -std=c++20 -O3 width_demo.cpp -o build/width
build/width >build/width.f32
.venv/bin/python width_compare.py > "$stage/width.log"
.venv/bin/python blind_test.py build/Width-Stock.wav build/Width-Experiment.wav build/Width-ABX.html >> "$stage/width.log"
cp "$stage/width.log" evidence/width.txt
cp build/Width.wav build/Width-ABX.html "$folder/"
for mode in plain steps; do
  build/PluginCheck_artefacts/Release/PluginCheck "$plugin" "$mode" >> "$stage/steps.log"
done
.venv/bin/python steps_compare.py >> "$stage/steps.log"
.venv/bin/python blind_test.py build/steps/Plain.wav build/steps/Moving.wav build/Steps-ABX.html >> "$stage/steps.log"
cp "$stage/steps.log" evidence/steps-demo.txt
cp build/Steps.wav build/Steps-ABX.html "$folder/"
cp build/steps/Dusk.txt "$folder/Steps.txt"
cp build/steps/Dusk.mid "$folder/Steps.mid"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" echo > "$stage/echo.log"
.venv/bin/python echo_compare.py >> "$stage/echo.log"
.venv/bin/python blind_test.py build/echo/Classic.wav build/echo/Dark.wav build/Delay-ABX.html >> "$stage/echo.log"
cp "$stage/echo.log" evidence/echo-demo.txt
cp build/Glass-Delay.wav build/Delay-ABX.html "$folder/"
cp build/echo/Glass.txt "$folder/Glass-Delay.txt"
cp "build/atlanta/After Hours.wav" "$folder/"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" mix > "$stage/mix.log"
.venv/bin/python mix_compare.py >> "$stage/mix.log"
.venv/bin/python blind_test.py build/mix/808-Original.wav build/mix/808-Asymmetric.wav build/Mixer-ABX.html >> "$stage/mix.log"
.venv/bin/python blind_test.py build/mix/Dusk-Original.wav build/mix/Dusk-Variation.wav build/Tuning-ABX.html >> "$stage/mix.log"
cp "$stage/mix.log" evidence/mix-demo.txt
cp build/Mixer-and-tuning.wav build/Mixer-ABX.html build/Tuning-ABX.html "$folder/"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" cv > "$stage/cv.log"
.venv/bin/python cv_compare.py >> "$stage/cv.log"
cp "$stage/cv.log" evidence/cv-demo.txt
cp build/Dusk-CV.wav build/cv/Dusk.mid build/cv/Dusk.txt "$folder/"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" rack > "$stage/rack.log"
.venv/bin/python rack_compare.py >> "$stage/rack.log"
for sound in 808 Glass; do
  page="build/Bentriarch-$sound-ABX.html"
  .venv/bin/python blind_test.py "build/rack/$sound-Bypass.wav" "build/rack/$sound-Rack.wav" "$page" >> "$stage/rack.log"
  cp "$page" "$folder/"
done
cp "$stage/rack.log" evidence/rack.txt
cp build/Rack-AB.wav "$folder/"
cp build/Bentriarch-12.wav "$folder/Flow.wav"
cp build/Bentriarch-10.wav "$folder/Listen.wav"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" tone > "$stage/tone.log"
.venv/bin/python tone_compare.py >> "$stage/tone.log"
.venv/bin/python blind_test.py build/Tone-A.wav build/Tone-Sweep.wav build/Tone-ABX.html >> "$stage/tone.log"
cp "$stage/tone.log" evidence/tone.txt
cp build/Tone-808.wav build/Tone-ABX.html "$folder/"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" mix-tone > "$stage/morph.log"
build/qa/venv/bin/python deep_tone_beat.py --mixer >> "$stage/morph.log"
unzip -q build/Bentriarch-Cinder.zip -d "$folder/Cinder"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" anchor > "$stage/anchor.log"
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" returns > "$stage/returns.log"
.venv/bin/python return_compare.py >> "$stage/returns.log"
.venv/bin/python blind_test.py build/returns/Bell-Dark.wav build/returns/Bell-Return.wav build/Return-ABX.html >> "$stage/returns.log"
cp "$stage/returns.log" evidence/returns.txt
cp build/Return-Beat.wav build/Return-Bell.wav build/Return-ABX.html "$folder/"
python3 factory_pack.py "$folder"
build/qa/venv/bin/python verify_factory_state.py "$folder" > "$stage/factory-state.log"
build/qa/venv/bin/python test_anchor_host.py "$plugin" "$folder/Factory sounds" >> "$stage/anchor.log"
.venv/bin/python anchor_compare.py >> "$stage/anchor.log"
.venv/bin/python blind_test.py build/anchor/Wide.wav build/anchor/Anchor.wav build/Anchor-ABX.html >> "$stage/anchor.log"
cp "$stage/anchor.log" evidence/anchor.txt
cp build/Bass-Anchor.wav build/Anchor-ABX.html "$folder/"
build/qa/venv/bin/python ring_compare.py "$plugin" > "$stage/ring.log"
.venv/bin/python blind_test.py build/Ring-1x.wav build/Ring-4x.wav build/Ring-ABX.html >> "$stage/ring.log"
cp "$stage/ring.log" evidence/ring.txt
cp build/Ring-Bells.wav build/Ring-ABX.html "$folder/"
build/qa/venv/bin/python ripple_beat.py "$plugin" > "$stage/ripple.log"
cp "$stage/ripple.log" evidence/ripple.txt
unzip -q build/Bentriarch-Ripple.zip -d "$folder/Ripple"
build/qa/venv/bin/python staircase_beat.py "$plugin" > "$stage/staircase.log"
cp "$stage/staircase.log" evidence/staircase-beat.txt
unzip -q build/Bentriarch-Staircase.zip -d "$folder/Staircase"
build/qa/venv/bin/python drive_beat.py "$plugin" > "$stage/kiln.log"
cp "$stage/kiln.log" evidence/kiln.txt
unzip -q build/Bentriarch-Kiln.zip -d "$folder/Kiln"
build/qa/venv/bin/python first_session.py "$plugin" "$folder/First session" > "$stage/first-session.log"
cp docs/First-session.txt "$folder/First session/Start here.txt"
cp "$stage/first-session.log" evidence/first-session.txt
cp docs/Mac-test.txt "$folder/Read me.txt"
cp vendor/JUCE/LICENSE.md "$folder/JUCE-LICENSE.md"
ditto -c -k --keepParent "$folder" "$stage/$name.zip"
ditto -x -k "$stage/$name.zip" "$stage/extract"
testplugin="$stage/extract/$name/Bentriarch.vst3"
codesign --verify --strict --deep "$testplugin"
build/qa/venv/bin/python test_first_session.py "$testplugin" >> evidence/first-session.txt
build/qa/venv/bin/python test_ripple_pack.py "$testplugin" >> evidence/ripple.txt
build/qa/venv/bin/python test_ripple_pack.py "$testplugin" Staircase >> evidence/staircase-beat.txt
otool -arch arm64 -l "$testplugin/Contents/MacOS/Bentriarch" | grep -A5 LC_BUILD_VERSION > evidence/mac-target.txt
build/PluginCheck_artefacts/Release/PluginCheck "$testplugin" > evidence/package-check.txt
cp "$stage/$name.zip" build/
shasum -a 256 "build/$name.zip" > evidence/package-sha256.txt
cat evidence/mac-target.txt evidence/package-check.txt
