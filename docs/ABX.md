# Blind listening and dry oscillator references

**No physical Matriarch pass has been verified.** The [listening kit](../build/Bentriarch-Listening.zip) contains twelve comparisons between software sounds. It is separate from the plugin archive. Rebuild it after the package renders with `.venv/bin/python anchor_beat.py`, `build/qa/venv/bin/python glide_beat.py /path/to/extracted/Bentriarch.vst3` and `build/qa/venv/bin/python listening_kit.py --plugin /path/to/extracted/Bentriarch.vst3` after running the mixer sweep in QA. Without the plugin argument the kit omits the last three comparisons. The [levels and audio IDs](../evidence/listening-kit.txt) identify each comparison.

Tests 11 and 12 use Dusk detuned with the same rolling chord MIDI and two ways of assigning oscillators. Reset assigns a separate oscillator to each new pitch. Paired + update redistributes the four oscillators with each change in chord size. Test 11 includes the After Hours backing stems. Test 12 isolates the instrument. [Render measurements](../evidence/voicing-beat.txt) cover both versions.

Run `build/qa/venv/bin/python test_listening_kit.py` after saving the full kit generator output to `evidence/listening-kit.txt`. The [archive check](../evidence/listening-check.txt) verifies the embedded WAVs against the expected audio IDs and measures loudness again after PCM conversion. It requires a difference below 0.1 LU per pair.

## Listening

Open one extracted HTML file locally in a desktop browser. Keep monitoring and system processing fixed. Play A, B and X to the end. Replay freely and choose the letter matching X. X repeats one of the two clips exactly. Both the A/B order and X choice are independently randomized per trial. A response counts only after all three complete. The page runs offline and holds results in memory until you select **Save results**. It has no account or upload step. The exported JSON includes the order, choice and number of completed plays on each trial.

Keep the original page with the JSON. To recompute the score, run the following with the corresponding filenames.

```sh
python3 score_abx.py 03-Beat.html Bentriarch-XXXXXXXXXXXX.json
```

The scorer hashes the decoded WAV bytes embedded in the page and checks the record against that ID. It checks trial counts, take order, completed play counts and valid choices. This guards against mixing files up. Neither the HTML nor JSON is tamper-proof.

Plan a single session before listening and keep all attempts. At chance, a fixed 12-trial session averages six correct. The one-sided probability of at least 10 correct under independent random guessing is 79/4096, about 1.93%. Repeated sessions or searching across patches change that interpretation. Scores describe discrimination of those exact clips under those conditions. They cannot identify a preferred sound, measure a hardware likeness percentage or demonstrate equivalence. Background noise, pitch, phase, onset shape and stereo differences can all provide clues.

## Comparing controlled recordings with the VST3

Use the [recording protocol](REFERENCE.md#controlled-recording-protocol) and the [MIDI kit](../build/Bentriarch-Reference.zip). Record three independent performances per waveform. Each performance of three-A3.mid has notes at 1, 4 and 7 seconds. Preserve the leading silence, the full ten seconds and native sample rate. Use a dry, isolated 8-foot oscillator and document the mixer knob, gain, pitch, tuning, firmware, tap and settings. Keep one performance aside for evaluation before fitting anything to the others. Keep source audio and generated pages private unless their use permits sharing. The page embeds playable extracts from the recording.

Run from the repository root with the QA environment from [testing](TESTING.md) and ffmpeg installed. Choose a new output directory for each pass.

```sh
python3 reference_clips.py
build/qa/venv/bin/python reference_abx.py /path/to/dry-saw.wav /path/to/Bentriarch.vst3 Saw build/held-out-saw --origin hardware
```

Supported waveforms are Saw, Square, Triangle and Pulse. The plugin Pulse uses 15.5% duty. This is a provisional model. The source declaration is supplied by the operator, defaults to unverified and cannot authenticate a hardware recording. The current binary hash lookup targets the Mac VST3 bundle.

- The analyzer accepts stereo PCM16 or PCM24 at 44.1, 48 or 96 kHz. It checks A3 pitch, gate duration, level consistency, onset drift and signal on both channels. Inspect report.json for the file hashes, requested plugin settings, native timing, harmonics, stereo correlation and measured levels.
- The actual VST3 receives the same MIDI at the recording rate in 127-frame blocks. It uses the symmetric mixer at unity drive with one oscillator at full level and other channels down, stereo low-pass filters wide open, resonance and tracking off, short attack and release, and full sustain. Ensure the recording was made with comparable settings. The knob-to-gain relationship remains uncalibrated.
- Each source contributes three 1.5-second excerpts with 50 ms of pre-attack. The first 5% crossing aligns the stereo pair without shifting channels independently. The two edges have 5 ms fades. Native measurements precede conversion to 48 kHz for the player. The browser may convert again to the output device rate. No pitch correction, time stretching or denoising is applied.
- Each side uses one fixed gain across all three notes. The intake rejects any playable note pair differing by more than 0.2 LU or exceeding −1 dBTP. It keeps plugin.wav and the original measurements separate from the listening gain. Give the listener only listen.html. The three notes rotate four times each. They are repeated exposures within a recording, not independent performances.

## Double-steal listening test

The [voice probe](VOICE-PROBE.md) compares the final phrase of an octave-separated performance after verifying the note assignments. It requires a separate mono capture. The two software listening controls are available separately from the 12-session kit.

## Software verification

The control reference uses the project's native C++ preview renderer. The other side uses the released VST3. No hardware comparison is implied. Generate the preview WAVs with the capture steps in run.sh, then run the following against the extracted 0.31 package.

```sh
build/qa/venv/bin/python test_reference_abx.py /path/to/Bentriarch.vst3
build/qa/venv/bin/python reference_abx.py build/capture/saw-48000.wav /path/to/Bentriarch.vst3 Saw build/abx-smoke --origin software
python3 test_score_abx.py
```

[Control runs](../evidence/abx-controls.txt) cover all four shapes at three rates plus deliberately defective material. The [automated browser record](../evidence/abx-automated.json) came from Chrome playing the 48 kHz saw control served locally on loopback. Automation chose A on every trial. Its seven correct responses validate playback, export and rescoring only. This fixture requires the original control audio ID. It is not a human listening result.
