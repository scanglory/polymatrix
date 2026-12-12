# Independent VST3 tests

Run from the project root on Apple Silicon with Xcode tools, Git, CMake, Python 3 and uv installed.

```sh
bash qa-mac.sh --setup
bash qa-mac.sh build/Bentriarch-0.20.0-Apple-Silicon.zip
```

Setup downloads pinned test tools into build/qa. Repeat only the second command for each build. The script extracts the package into a fresh folder, verifies the signature and runs the [Steinberg SDK validator](https://github.com/steinbergmedia/vst3sdk) and [pluginval](https://github.com/Tracktion/pluginval) at strictness 10 with seed 1742 and buffers from 32 to 1024 frames. The tools stay outside the release. See [results and package hash](../evidence/independent-hosts.txt).

[Pedalboard](https://github.com/spotify/pedalboard) hosts the VST3 and renders 32 oscillator solos. The [CSV](../evidence/voice-windows.csv) compares measured MIDI pitches and silence with hand-written software expectations. The analyzer removes DC and checks a 240 ms window starting 210 ms after each event. RMS below 0.0001 counts as silence. A dominant spectral peak determines the nearest note. This checks stable assignments. It cannot establish transition timing, tuning accuracy or timbral similarity.

A separate test measures oscillator 2 over a held bass, using the first 8 ms rolling RMS drop below half the pre-release reference. Each result subtracts the zero-hold baseline at that sample rate, with 2 ms tolerance. It also checks arpeggiator sustain pedal release and replacement of a latched pitch. A [community firmware report](https://github.com/benjamindehli/matriarch-firmware-fixes) motivated the 5, 50 and 125 ms probes. Those settings are experimental. We have no measurements from a physical unit.

[Delay timing tests](../evidence/delay-host.txt) send a note at 50 ms, use a tapped 90 BPM clock, then check onsets at 383.33 and 1050 ms. The VST3 is reloaded from its serialized state with a different buffer size. The complete stereo renders must match sample for sample.

## Compare a Matriarch

Run `python3 reference_clips.py` and follow the optional mono recording instructions in [the MIDI kit](../build/Bentriarch-Reference.zip). Use 32 aligned mono WAVs and a consistent recording level. Noise, bleed, excessive release or clipping can invalidate the comparison. Check discrepancies by ear and inspect the waveform before changing allocation rules.

```sh
build/qa/venv/bin/python voice_capture.py /path/to/mono-takes --out build/hardware.csv
```

A difference returns a nonzero exit code and appears in the CSV. Keep the original stereo passes for level-matched blind listening. FL Studio project recall and live controller response still need separate testing.
