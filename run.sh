#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p evidence
cmake --build build --config Release --target SoundLab -j 6 > evidence/build.log 2>&1
bin=build/SoundLab_artefacts/Release/SoundLab
file "$bin"
"$bin" --render
shasum -a 256 evidence/*.wav > evidence/hashes.txt
"$bin" --render
shasum -a 256 -c evidence/hashes.txt > evidence/repeat.log
"$bin" --preview > evidence/device.log
.venv/bin/python analyze.py > evidence/transients.txt
"$bin" --midi-test > evidence/midi.txt
.venv/bin/python test_compare.py > evidence/comparison-test.txt
clang++ -std=c++20 -O3 probe.cpp -o build/probe
build/probe
.venv/bin/python source_test.py
clang++ -std=c++20 -O3 capture.cpp -o build/capture-render
build/capture-render
.venv/bin/python capture.py --generate > evidence/capture-test.txt
.venv/bin/python test_clip.py >> evidence/capture-test.txt
.venv/bin/python narrow_test.py > evidence/narrow.txt
"$bin" --narrow-test > evidence/narrow-midi.txt
clang++ -O3 -std=c++20 chord_probe.cpp -o build/chord_probe
build/chord_probe
.venv/bin/python chord_test.py
clang++ -std=c++20 -O3 signal_test.cpp -o build/signals
build/signals > evidence/signals.txt
clang++ -std=c++20 -O3 delay_test.cpp -o build/delay_test
build/delay_test > evidence/delay.txt
clang++ -std=c++20 -O3 filter_test.cpp -o build/filter_test
build/filter_test > evidence/highpass.csv
"$bin" --series-test > evidence/series-midi.txt
"$bin" --parallel-test > evidence/parallel-midi.txt
clang++ -std=c++20 -O3 routing_test.cpp -o build/routing_test
build/routing_test > evidence/routing.txt
clang++ -std=c++20 -O3 articulation_test.cpp -o build/articulation_test
build/articulation_test > evidence/articulation.txt
clang++ -std=c++20 -O3 audition.cpp -o build/audition
build/audition
clang++ -std=c++20 -O3 motion_probe.cpp -o build/motion
build/motion
.venv/bin/python motion_test.py > evidence/modulation.txt
.venv/bin/python check_demo.py > evidence/demo08.txt
clang++ -std=c++20 -O3 matrix_test.cpp -o build/matrix-test
build/matrix-test > evidence/matrix.txt
"$bin" --narrow --patch patches/tidal.matrix </dev/null >build/roundtrip.matrix
"$bin" --narrow --patch build/roundtrip.matrix </dev/null >build/reloaded.matrix
cmp build/roundtrip.matrix build/reloaded.matrix
clang++ -std=c++20 -O3 preset_test.cpp -o build/preset-test
build/preset-test > evidence/recall.txt
cmake --build build --config Release --target BentriarchApp -j 6 > build/play.log 2>&1
build/BentriarchApp_artefacts/Release/Bentriarch.app/Contents/MacOS/Bentriarch --self-test > evidence/play.txt
clang++ -std=c++20 -O3 preset_test.cpp -o build/preset-test
build/preset-test > evidence/recall.txt
cmake --build build --config Release --target BentriarchSynth_VST3 PluginCheck -j 6 > build/plugin.log 2>&1
build/PluginCheck_artefacts/Release/PluginCheck build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3 > evidence/plugin.txt
clang++ -std=c++20 -O3 performance_test.cpp -o build/performance
build/performance > evidence/performance.txt
clang++ -std=c++20 -O3 cv_test.cpp -o build/cv_test
build/cv_test > evidence/cv.txt
clang++ -std=c++20 -O3 mixer_test.cpp -o build/mixer_test
build/mixer_test > evidence/mixer.txt
.venv/bin/python test_mixer_capture.py > evidence/mixer-capture.txt
clang++ -std=c++20 -O3 unison_test.cpp -o build/unison_test
build/unison_test > evidence/unison.txt
