# Identifying a voice assignment from one take

A single mono recording can now test how four oscillators share keys. The test is experimental. We have verified the procedure using the Apple Silicon VST3. No physical Matriarch result is available.

## Capture

Extract the [reference kit](../build/Bentriarch-Reference.zip). Follow **Voice probe.txt** and keep **Voice checklist.csv** separately from the anonymous recordings. Start with Probe-Four.mid in four-note mode. Record a separate pass with Probe-Duo.mid in two-note mode. Use a separate take for every switch combination. The two original probes take 12 recordings. The optional rotation test adds six. Keep repeats separately. The existing solo protocol remains useful for isolating unexpected results and measuring gate timing.

The manual describes round-robin assignment, unison, update and restoration in settings 4.2 through 4.5 on pages 68 and 69. Keep Round-Robin set to On with Reset. The analyzer compares six candidate behaviors for each mode.

| Candidate | Unison | Update | Restore |
|---|---|---|---|
| Reset | Off | — | Off |
| Reset + recall | Off | — | On |
| Paired | On | Off | Off |
| Paired + update | On | On | Off |
| Paired + recall | On | Off | On |
| Update + recall | On | On | On |

The candidate describes how the recording behaved on this phrase. It cannot establish the actual switch settings. After analysis, compare the result with the recorded settings, check repeat takes and investigate discrepancies before changing the engine.

## Round-robin and restoration

Play **Probe-Rotation.mid** at 120 BPM with four voices and Unison off. Keep all 20.5 seconds. Use the same triangle tuning, oscillator ranges and recording levels as Probe-Four. Select the six Rotation rows in the checklist. These cross all three Round-Robin choices with Restore off and on. The separate Rotation.mid file is for oscillator solos.

The opening chord establishes the starting oscillator and the first steal checks restoration. The next phrase releases A while B continues, then brings in C. First free reuses the lowest open oscillator. The final D advances continuous rotation. At 13 seconds a fresh phrase repeats the open-slot challenge and displaces two keys. The analyzer commits to one prediction before evaluating that ending. At 17 seconds releasing D can bring back C. Releasing F half a second later can bring back B.

```sh
build/qa/venv/bin/python identify_voices.py Rotation take17.wav build/take17
build/qa/venv/bin/python voice_abx.py Rotation take17.wav /path/to/Bentriarch.vst3 build/listen17 --origin hardware
```

The report records initial_rotation as a zero-based offset. For continuous rotation, the listening tool plays up to three isolated notes before the recording begins to put the software on the same starting oscillator. It discards the extra second and retains the original MIDI timing. Reset and First free always start on the first oscillator in this model. In Duo, a single open slot leaves no choice between those two policies, so this test uses Four.

[Software results](../evidence/rotation-probe.txt) cover all six combinations, four starting positions for both continuous settings, noisy copies and 30 substituted endings. The [48 kHz windows](../evidence/probe-Rotation.csv) and [blind control](../build/Probe-Rotation.html) use software with continuous rotation, restoration and a two-slot offset. The blind pair varies oscillator tuning and drift while matching the assignment.

## Analyze

Use the Python environment from [host testing](TESTING.md). Pass the voice mode, the mono recording and a new directory. No setting label goes into the analysis.

```sh
build/qa/venv/bin/python identify_voices.py Four take01.wav build/take01
```

- **windows.csv** lists every oscillator after each event. A through F are MIDI notes 65 through 70. A dash indicates a quiet register. A question mark indicates an ambiguous measurement.
- **result.json** lists competing predictions and the conflicts for each. A candidate requires an exact unique match on the first part of the recording. The command returns a nonzero status for ambiguity, disagreement or bad input.
- The final phrase starts at 8 seconds in Duo and 11 seconds in Four. It introduces two extra keys beyond capacity before any key is released. Predictions for that phrase are checked only after choosing a candidate. This tests which of two displaced pitches returns first. A wrong ending never triggers a search for a better setting.

The oscillator octave switches separate the fundamentals into four bands. Each band spans the played notes with 65 cents of margin. The FFT uses a Hann window 170–460 ms after each event. The shared calibration chord occurs at 1.5 seconds in Duo and 2.5 seconds in Four. Each oscillator must be within 30 cents and have adequate signal above the lead-in noise. After calibration, peaks below 12% of reference amplitude count as quiet. Sounding notes must be within ±4 dB and 28 cents, with no competing peak above 30% outside a 7 Hz radius. These limits are software choices. Strong harmonics, bleed, mismatched tuning or gain changes can distort the result. The test cannot measure latency, short retriggers or the full release curve.

## Listen to the final phrase

For a controlled hardware recording, use the same WAV and mode. Choose another new output directory.

```sh
build/qa/venv/bin/python voice_abx.py Four take01.wav /path/to/Bentriarch.vst3 build/listen01 --origin hardware
```

Use `--origin software` for simulations. The origin label is supplied by the operator. Keep the original audio and recording notes. The host plays the same MIDI through the plugin and checks the assignment again. Only matching assignments proceed. The comparison uses the mono source and left plugin output, both duplicated to stereo. It aligns the final phrase by the first clear onset within 20 ms, keeps 50 ms of lead-in and 500 ms of release, resamples to 48 kHz and matches integrated loudness. The boundaries have short fades. Pitch, drift, room noise and timbre stay in the comparison. An audible difference might come from any of these.

Open **listen.html** locally. Follow the [12-trial protocol](ABX.md). **session.json** records the operator label, settings, source and plugin hashes, MIDI hash, onset offsets, playback levels and test audio ID. Do not inspect it before listening.

## Software controls

Run `python3 reference_clips.py` then `bash qa-voice-probe.sh /path/to/Bentriarch.vst3`. [Results](../evidence/voice-probe.txt) include all six settings in each mode, noisy PCM16 copies and all 60 wrong-ending substitutions. The listening controls use a second VST3 performance with oscillator 2, 3 and 4 offsets of +8, −6 and +5 cents and drift set to 1. The reference render uses zero offsets. [Duo windows](../evidence/probe-Duo.csv) and [Four windows](../evidence/probe-Four.csv) correspond to the 48 kHz variations.

[Two-note software listening test](../build/Probe-Duo.html) · [Four-note software listening test](../build/Probe-Four.html)
