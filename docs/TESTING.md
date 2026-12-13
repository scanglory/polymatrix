# Independent VST3 tests

Run from the project root on Apple Silicon with Xcode tools, Git, CMake, FFmpeg, Python 3 and uv installed.

```sh
bash qa-mac.sh --setup
bash qa-mac.sh build/Bentriarch-0.77.0-Apple-Silicon.zip
```

Setup downloads pinned test tools into build/qa. Repeat only the second command for each build. The script extracts the package into a fresh folder, verifies the signature and runs the [Steinberg SDK validator](https://github.com/steinbergmedia/vst3sdk) and [pluginval](https://github.com/Tracktion/pluginval) at strictness 10 with seed 1742 and buffers from 32 to 1024 frames. The tools stay outside the release. See [results and package hash](../evidence/independent-hosts.txt).

[Pedalboard](https://github.com/spotify/pedalboard) hosts the VST3 and renders 60 oscillator solos with `--extended`. The [CSV](../evidence/voice-windows.csv) compares measured MIDI pitches and silence with hand-written software expectations. The analyzer removes DC and checks a 240 ms window starting 210 ms after each event. RMS below 0.0001 counts as silence. A dominant spectral peak determines the nearest note. This checks stable assignments. It cannot establish transition timing, tuning accuracy or timbral similarity.

[Overlap tests](../evidence/overlap-host.txt) cover nine MIDI sequences at two buffer sizes, three rates and four playing modes. All 216 renders must have signal between 520 and 790 ms and fall below 0.0001 peak from 1 s onward after release at 800 ms. Six more renders isolate oscillator 1 during a fifth-note steal. With recall on, releasing the fifth note restores the remaining low key. With recall off, that slot stays silent. The [0.29 bank regression](../evidence/overlap-legacy.txt) compares each original six-second MIDI example with 0.30.

Each positive-velocity Note On requires a corresponding Note Off or zero-velocity Note On on its own channel. A lost release can leave a pitch held. CC120 and CC123 clear all channels. Channel-specific sustain shares the same instrument, velocity and pitch bend. The standalone [MIDI test](../evidence/midi.txt) checks Hold with separate channel pedals and recovery after queue overflow.

To regenerate the separate [808 comparison](../evidence/overlap-beat.txt), run `build/qa/venv/bin/python overlap_beat.py /path/to/0.29/Bentriarch.vst3 /path/to/0.30/Bentriarch.vst3` after the Atlanta stems are built. Keep the previous package's Factory sounds directory beside its plugin. The script checks identical bass before the first release, then measures raw bass during the overlap tail and matches loudness across the two full mixes.

A separate test measures oscillator 2 over a held bass, using the first 8 ms rolling RMS drop below half the pre-release reference. Each result subtracts the zero-hold baseline at that sample rate, with 2 ms tolerance. It also checks arpeggiator sustain pedal release and replacement of a latched pitch. A [community firmware report](https://github.com/benjamindehli/matriarch-firmware-fixes) motivated the 5, 50 and 125 ms probes. Those settings are experimental. We have no measurements from a physical unit.

[Delay timing tests](../evidence/delay-host.txt) send a note at 50 ms, use a tapped 90 BPM clock, then check onsets at 383.33 and 1050 ms. The VST3 is reloaded from its serialized state with a different buffer size. The complete stereo renders must match sample for sample.

[Width tests](../evidence/width-host.txt) compare two pulse-width profiles with concurrent FM and PWM. A saw serves as a negative control. The [patch study](../evidence/patchbook-host.txt) combines wheel modulation of pitch and filter cutoff with LFO rate modulation, inspired by performance notes on pages 11 and 14 of the [Moog Dark Patchbook](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Dark_Patchbook.pdf). It checks whether those techniques work together in the plugin, using an original patch at 128 BPM.

For the external processing test, run the package script. It combines the original After Hours drum stems and feeds them to the two VCF inputs. The main pair at unity and the pre-volume pair must match exactly. The host repeats the render with Volume at zero and a different buffer size. The main pair must be silent and the pre-volume pair must match the first render. See [external check](../ExternalCheck.h).

The [native stress check](../evidence/width-stress.txt) automates extreme input combinations while hard sync runs. Rebuild it with `clang++ -O2 -std=c++20 -fsanitize=address,undefined width_stress.cpp -o build/width_stress` and execute `build/width_stress`. It checks finite outputs and unity routing. See [the separate harmonic sweep](SAMPLED-REFERENCES.md) for spectral comparisons.

## Factory sound checks

The demo renderer and built-in menu use [one bank](../FactorySounds.h). The native editor check steps through 21 entries, tests A/B recovery after editing, and checks that an existing recorded step survives. During packaging, each demo exports a .vstpreset through the VST3 host interface. The test reads it back from disk into a new instance and renders the same first six seconds at 48 kHz. [Peak and RMS differences](../evidence/factory.txt) must stay below 0.0001 absolute peak and 0.00001 relative RMS. These limits admit small floating-point differences. This is a preset recall test. It does not compare a Matriarch against the software.

After extraction, [Pedalboard](../evidence/factory-host.txt) independently loads all 20 distributed presets and plays the paired MIDI for six seconds at 127 frames per block. The test checks signal level, duration, stereo layout and finite samples. Importing a .vstpreset in FL Studio remains untested.

The [37.5-second reel](../build/Factory-Reel.wav) uses the extracted plugin and MIDI pairs in Pedalboard. Rebuild with `build/qa/venv/bin/python factory_reel.py "/path/to/Bentriarch.vst3"` with the Factory sounds directory beside the plugin. Each pair uses the same MIDI and a constant gain per clip. The bass excerpt skips the initial two bars. [Cue sheet](../evidence/factory-reel.txt) lists integrated loudness and true peaks. The reel is separate from the release ZIP.

## Compare a Matriarch

For a first pass at note stealing and restoration, use the [single-take protocol](VOICE-PROBE.md). It reserves the final phrase for an independent prediction. The separate solo tests below cover more routing options and measure gate closures.

Run `python3 reference_clips.py` and follow the optional mono recording instructions in [the MIDI kit](../build/Bentriarch-Reference.zip). The original bank uses 32 aligned mono WAVs. Add `--extended` for all 60, or use `--case Rotate` for just Rotate-1.wav through Rotate-4.wav. Both analyzers accept the same flags. Keep a consistent recording level. For continuous rotation, verify the first assigned oscillator before comparing the four solos. Noise, bleed, excessive release or clipping can invalidate the comparison. Check discrepancies by ear and inspect the waveform before changing allocation rules.

```sh
build/qa/venv/bin/python voice_capture.py /path/to/mono-takes --out build/hardware.csv
```

A difference returns a nonzero exit code and appears in the CSV. Keep the original stereo passes for level-matched blind listening. FL Studio project recall and live controller response still need separate testing.

## Offline listening and capture checks

See [ABX protocol](ABX.md) for VST3 reference rendering, calibration checks, the software-only controls and score verification.

## Tone recall and sweep

The editor test saves an edited B side at 37%, opens the state on a new processor, checks both parameter sets and a recorded note, then loads a state without a pair. A held 808 tests 0%, 50%, 100%, 50%, 0% against the expected cutoff (515, 1030, 2060 Hz) and rack blend. The [test source](../SequenceCheck.h) also generates a component state with After Hours 808 and a brighter Weight 808. The JUCE host loads this into the compiled VST3 and saves and reloads it through the host interface.

Run the following from the project root after building both targets.

```sh
build/PluginCheck_artefacts/Release/PluginCheck build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3 tone
.venv/bin/python tone_compare.py
```

The [three peak errors](../evidence/tone.txt) compare A with B turned down to 0% at 512 frames, B with A turned up to 100% at 127 frames, and a repeated 128-frame sweep with and without a host save cycle. The direct references use 128 frames. The two patches differ only in supported controls. Other pairs can retain different pitches, routing and envelope settings at the same Tone position. The test does not establish identical sweep timing across buffer sizes. The ABX file uses software on both sides.

## Attenuated audio paths

The [independent host test](../test_utility_audio.py) renders every destination, distributing the eleven tests across six rows. A 220 Hz signal must reach its intended side, and a route at zero gain must still break the original input. The test saves each patch and reloads it at a different buffer size. The [results](../evidence/utility-audio.txt) include polarity, summing cancellation, the 1 to 2 normal, disconnection by either type of output and the 220/660 Hz products of multiplying 220 Hz and 440 Hz sines. The latter tests run at 44.1, 48 and 96 kHz. This samples the combinations of rows and destinations.

The [native transition test](../evidence/utility-transitions.txt) drives the CV and audio branches simultaneously. It checks steady DC rejection, input restoration and a rapid sequence of destination changes. Peak readings here are internal branch values before the instrument output gain.

```sh
clang++ -std=c++20 -O2 -Wall -Wextra -Werror utility_audio_test.cpp -o build/utility_audio_test
build/utility_audio_test
build/qa/venv/bin/python test_utility_audio.py "/path/to/Bentriarch.vst3"
build/qa/venv/bin/python test_utility_legacy.py "/path/to/0.24/Bentriarch.vst3" "/path/to/0.25/Bentriarch.vst3"
```

The [migration comparison](../evidence/utility-legacy.txt) requires the 0.24 Factory sounds folder next to its VST3. For each of its 17 presets the new processor starts with all six audio connections assigned to VCA 2. Loading the preset must disconnect them and match six seconds of the old plugin at 48 kHz and 127 frames per block.

The [Glass comparison](../evidence/alloy.txt) uses the same MIDI and two software presets. The filter envelope also changes oscillator 3 gain in Glass Alloy, so the comparison includes both attenuator connections. The blind test measures whether a listener distinguishes these two sounds. It does not compare either sound with hardware.

### Release timing

The stable-note test includes the 6-second key-up in Four and FourRecall and all final note-offs. The [timing analyzer](../release_windows.py) checks 98 transitions in 60 solo recordings with `--extended`, or 54 transitions in the original 32 recordings, where the software expects a sounding oscillator to go silent. Run it on aligned solo WAVs with `build/qa/venv/bin/python release_windows.py /path/to/solos build/releases.csv`. Keep the leading and trailing silence. For hardware, review all rows including unexpected holds and recovered levels. Use the pitch analysis separately to check which note was present before and after the change.

The [software measurements](../evidence/release-windows.csv) report the center of a 16 ms RMS window that falls below half of the previous note's RMS and stays there for 20 ms. A subsequent recovery within the analysis interval is flagged. The local reference must exceed the initial noise by 20 dB. Even an abrupt cut reads around 4 ms because of windowing. These offsets include the envelope, smoothing and filter response. They do not directly measure MIDI latency. [Synthetic cases](../test_release_windows.py) include known 0, 5, 50 and 125 ms gate holds, early releases, short dips, missing notes and sustained signals.

### Bell comparison inside the beat

After packaging, run `.venv/bin/python alloy_beat.py` and `.venv/bin/python blind_test.py build/Glass-beat.wav build/Glass-Alloy-beat.wav build/Alloy-Beat-ABX.html`. Four bars starting at the first kick use six unchanged After Hours stems. Both dry VST3 bell parts are level-matched before mixing, then the complete mixes are matched with a single gain each. The second mix begins at 7.5 seconds. [Levels](../evidence/alloy-beat.txt) include both stages.

## Utility oversampling

Run `build/qa/venv/bin/python test_ring_host.py /path/to/Bentriarch.vst3`. This loads the binary in Pedalboard. A sine at frequency f drives the gain of a second sine at twice f. Routing directly to VCA 1 isolates their difference at f and sum at 3f. The test measures the latter relative to the former with a Hann window and seven-bin band power. At key 107 both products should pass. At keys 120, 121 and 122 the upper one crosses Nyquist. The expected fold is at the session rate minus 3f. The test doubles both frequencies for 96 kHz. The difference product must remain present, with at least 70 dB separation for the nine above-Nyquist cases. Key 120 also runs at 127 and 512 frames. See the [extracted plugin results](../evidence/ring-host.txt).

The [filter sweep](../evidence/utility-filter.txt) reconstructs the four impulse phases, checks ring-buffer wrap and measures 20,001 frequencies. The 256-tap low-pass operates before downsampling. At 48 kHz the group delay is about 0.66 ms. The passband check ends at 20,160 Hz at that rate. The [stress render](../evidence/ring-stress.txt) measures one second per mode on this machine, with a [separate sanitizer run](../evidence/ring-sanitized.txt). Switches change every 127 frames, combining hard sync, mixer mode changes, repatching and changing oversampling. Peaks here precede plugin output attenuation. These are isolated engine timings under variable load.

```sh
clang++ -std=c++20 -O3 utility_filter_test.cpp -o build/utility_filter_test
build/utility_filter_test
clang++ -std=c++20 -O3 ring_stress.cpp -o build/ring_stress
build/ring_stress
clang++ -std=c++20 -O2 -fsanitize=address,undefined -fno-sanitize-recover=all ring_stress.cpp -o build/ring_sanitize
build/ring_sanitize
build/qa/venv/bin/python test_utility_legacy.py /path/to/0.25/Bentriarch.vst3 /path/to/0.26/Bentriarch.vst3
```

[Migration](../evidence/ring-legacy.txt) checks six seconds per preset, including the previous Glass Alloy patch. In 0.26 the old multiply mode is selected when a saved scene lacks an oversampling field and has at least one audio route active. A scene with no active connections defaults to 4×. Projects that connect these later through automation may need to select 1× manually. The routine covers saved preset state, not DAW automation lanes.

[Ring-Bells.wav](../build/Ring-Bells.wav) uses Glass Alloy MIDI at 128 BPM. Change oscillator 2 to saw and oscillator 3 to square. Set attenuator 1 to VCA 1. On More routes, use Osc 2 with Osc 3 as gain CV, zero amount and VCA 2 as output. The [two clips](../evidence/ring.txt) change only oversampling before independent constant gain matching. This listening comparison includes the mode's phase and bandwidth changes as well as alias reduction. Both sources are Bentriarch.

## Bass Anchor

Run package-mac.sh before qa-mac.sh. [Filter tests](../evidence/anchor-filter.txt) cover the crossover in isolation. The [host test](../evidence/anchor-host.txt) measures a fixed-gain Wide Body 808 phrase at 44.1, 48 and 96 kHz. Mid is half the sum and side is half the difference. The analysis uses sixth-order Butterworth filters below 90 Hz and above 350 Hz. At 160 Hz the low mid must land within 0.5 dB of the centered version, low side must drop by over 18 dB, and high side must stay within 1 dB of the wide version. High side level alone cannot establish perceived width. [Legacy recall](../evidence/anchor-legacy.txt) uses test_utility_legacy.py with 0.26 and 0.27.

[Listening excerpts](../evidence/anchor.txt) use one gain per stereo excerpt. Fold-down reuses those gains. Run `.venv/bin/python anchor_beat.py` for the [two-bar mix](../evidence/anchor-beat.txt). Both versions share the same kick ducking and bass fader before whole-mix loudness matching.

## Keyboard and glide checks

[Engine tests](../evidence/glide-engine.txt) check rising and falling intervals, mode changes, gate pauses, redirection and legato at three rates. [VST3 measurements](../evidence/glide-host.txt) estimate MIDI pitches from sine zero crossings after reloading state. A 400 ms glide starts at 0.2 s and moves up six semitones. The last key lifts 150 ms into the slide. At 0.4 s Fixed time should be halfway, Fixed rate should have reached its endpoint and Exponential should be close to its target. A gated fixed-time slide stays at MIDI 62.25 through release. The estimate averages a 48 ms window and includes oscillator smoothing. [Migration](../evidence/glide-legacy.txt) compares six seconds of each 0.27 preset with 0.28 after preloading other priority and glide choices.

Rotation.mid leaves a hole in the oscillator assignments. FirstFree should reuse oscillator 1 at 2.5 s while Reset and Rotate should use oscillator 3. The next phrase at 4 s separates Reset and Rotate. DuoPairs1–4 use Duo.mid to expose the effect of updating unison and restoring a stolen key. [Negative controls](../evidence/voice-negative.txt) deliberately pair five wrong recordings with software expectations, requiring the first detected discrepancy at the correct event and a separate closure error. These cases validate the analysis process. They have no physical recording as ground truth.

### Measuring the glide curve from audio

Follow the Glide.mid instructions in the [reference kit](../build/Bentriarch-Reference.zip). Keep at least ten seconds of aligned mono audio at 44.1, 48 or 96 kHz including the one-second lead. For each take, use `build/qa/venv/bin/python glide_capture.py /path/to/take.wav`. The script filters a clean triangle and estimates pitch from the interval between successive positive zero crossings. It checks settled tuning, missing cycles and large pitch reversals, then reports elapsed milliseconds at 10%, 50% and 90% of the measured semitone interval. The times include MIDI and interface delay. Compare the differences between crossings to cancel fixed latency.

[Software controls](../evidence/glide-capture.txt) use the extracted VST3. With Fixed rate the six-semitone slide takes half the 10–90% time of the octave. Fixed time and Exponential take the same time across intervals, but Exponential reaches the midpoint much earlier. Inspect individual upward and downward measurements before averaging. A single panel setting cannot calibrate the full knob range. This analyzer assumes a monophonic, in-tune triangle without vibrato or processing and rejects slides too short to measure or too long to settle. It does not authenticate the source.

## Utility returns

The two selectors on each row map to independent source and return parameters. The original parameter range is unchanged. The [editor test](../SequenceCheck.h) selects all seven taps on each of twelve menus and then restores a direct source. [Migration](../evidence/returns-legacy.txt) starts the newer VST3 with all returns set to Euro R, then loads each 0.28 preset and checks six seconds of audio for exact equality.

[Host tests](../evidence/returns-host.txt) compare a return used directly against the same return modulating a DC source. The source feeds one side and the return feeds the opposite VCA. Muting just the source should silence the destination. A second test routes VCF 2 into VCF 1, then adds a return with opposite polarity and checks the null.

[Loop tests](../evidence/returns-loop.txt) check six rows against preceding-frame values, including polarity, during changing feedback configurations. [Switch tests](../evidence/returns-switch.txt) alternate a sine oscillator and VCF 2 on a held key. [Live automation](../evidence/returns-live.txt) also switches to Euro R and Mixer out in the VST3. It checks the largest sample step relative to steady playback in this specific low sine example, plus exact equality across two buffer sizes. Gain CV and input changes fade independently over about four milliseconds on the utility audio path. Abrupt destination changes, high resonance and other feedback configurations can produce different results. The test peaks are observations and do not bound all patches.

The [matched examples](../evidence/returns.txt) use the same bell MIDI with and without both wet returns connected. The left echo takes a nominal 234.375 ms at 128 BPM. Both renders must be identical for the first 234 ms and differ before 250 ms. The beat uses the same six other stems and one common bell fader before loudness matching.

The 0.29 ZIP was signed before removing a duplicate, unused copy of the Glass Return settings inside the step-sequencer recipe. No preset combines these flags. The [bank comparison](../evidence/returns-bank.txt) checks six seconds of each of the 20 exported presets between the extracted ZIP and the rebuilt source. The release checksum and independent validator results refer to the ZIP.

## External clock input

With an external Step clock selected, the **One step** setting keeps the original trigger behavior. Select 1 through 12, 24 or 48 PPQN to follow tempo. The Arp division sets the step interval. Free falls back to sixteenths in this mode. Arp speed CV shifts the division. Swing changes alternating step durations. The Arp / Tap delay follows the measured quarter note while the clock is locked.

The first rising edge starts playback. Timing between pulses becomes available after the second edge. For sparse clocks, start the clock before playing so the first interval has a tempo estimate. The engine interpolates up to the next expected pulse, waits on a late edge and loses lock after two missed intervals. The acquisition timeout is four seconds. Pulses implying over 600 BPM are ignored. These are implementation choices pending hardware testing.

The [timing sweep](../evidence/pulse-clock.txt) measures 14 pulse resolutions, six divisions and two swing settings at each of three rates. It checks the final two quarters against an independent beat grid after two quarters of acquisition. A second pass runs 16 bars of swung triplets at 128 BPM. It rounds the source pulse times to whole samples at 4, 12, 24 and 48 PPQN and compares all 192 note times per run with the ideal fractional grid. The [plugin test](../evidence/pulse-clock-host.txt) places a 24 PPQN signal and an unrelated pulse train on opposite audio channels. It swaps channels, changes tempo, checks audible attack and silence windows, stops the input, then compares 127 and 512 frame renders after state recall. The [bank comparison](../evidence/pulse-legacy.txt) starts the new instance at 48 PPQN and verifies that loading each 0.30 preset restores One step and produces identical audio on its original MIDI.

To regenerate the [clock demo](../evidence/pulse-beat.txt), keep the extracted Factory sounds beside the VST3 and run these commands after packaging and QA.

```sh
build/qa/venv/bin/python pulse_beat.py /path/to/Bentriarch.vst3
```

The script writes a 24 PPQN stereo WAV and a MIDI file. PluginCheck reads both into a loaded instance, exports two VST3 presets and reloads each in a separate instance. The repeated render must match sample for sample. The [clock pack](../build/Bentriarch-Clock.zip) includes the inputs, presets, matched mixes, offline blind tests and three aligned stems. The stem test checks both summed true peaks and the maximum error against the matched mix after a constant level adjustment.

## Independent patterns

Run from the project root after building PluginCheck and rendering the Atlanta stems.

```sh
bash qa-independent.sh /path/to/Bentriarch.vst3
build/qa/venv/bin/python independent_beat.py /path/to/Bentriarch.vst3
build/qa/venv/bin/python test_independent_pack.py /path/to/Bentriarch.vst3
```

[Sequence tests](../evidence/independent-sequence.txt) cover leading rests, first-note transposition of a chord, ties, ratchets, overlapping live and generated notes, panic and CV-only playback. A deterministic 120,000-frame stress test checks the set of pitches after random mode changes, held keys and external clock events under address and undefined-behavior sanitizers. The plugin test sets up the editor controls and writes presets via a separately loaded VST3. Pedalboard loads them and checks pitch and rest windows at 44.1, 48 and 96 kHz. It verifies live notes over a sequence, first-note and middle-C transposition, silent pattern playback until a CV path is connected or a key is pressed, and exact state recall at 127 and 512 frames. CC120 and CC123 stop independent playback until Run is cycled.

The [bank check](../evidence/independent-legacy.txt) starts the new instance in Independent and CV only. Each 0.31 preset must restore Middle C with CV only off, and reproduce six seconds of the old MIDI example sample for sample.

The [performance pack](../build/Bentriarch-Independent.zip) contains Underpass and Afterglow with the matching MIDI, five time-aligned stems and four 12-trial ABX tests. The [render log](../evidence/independent-beat.txt) measures the bass and live lead in two windows and reports the fixed-gain stem combinations. Only the live MIDI changes between the Underpass passes. In Afterglow only Run changes. Instrument playback uses the audio callback and the patch's 128 BPM tempo, without a DAW playhead position. Restart Run for a fresh downbeat. FL Studio transport and controller behavior remain unverified.

The [archive test](../evidence/independent-pack.txt) uses the actual ZIP as its only performance input. It renders the presets and MIDI at 256 frames, applies the same fades and ducking and fits a single gain for each stem. It compares the summed stems to the final PCM16 audio and verifies each ABX audio ID against the embedded WAVs. All four comparisons have the same PCM samples in the linear and blind versions.

## Cutoff and performance settings

Run `bash qa-modulation.sh /path/to/0.32/Bentriarch.vst3 /path/to/0.33/Bentriarch.vst3 /path/to/current/Bentriarch.vst3` after extracting the packages. Leave Factory sounds next to each plugin. Generate the Atlanta stems with package-mac.sh first. The [results](../evidence/modulation-ranges.txt) cover 44.1, 48 and 96 kHz. Pitch measurements use the peak of a Hann-windowed steady sine, allowing 0.5 Hz error. Wheel input uses full negative and half positive travel. Changing the pitch range leaves the wheel available to the modulation matrix. The new square mode uses the positive half-cycle and zero. The auxiliary CV test counts edges, allowing one cycle at the observation boundary. The noise test checks that utility and S/H taps follow the same filtered source. Exact hardware gain and frequency response remain open.

The comparison uses the 0.34 factory preset Wide Body 808. The 128 BPM MIDI includes wheel movements. The [beat and solo measurements](../evidence/bend-beat.txt) use fixed gain per clip with integrated loudness within 0.1 LU. The playback switches at 3.75 s. This is a software comparison.

## Envelope trigger routes

Open CV and select More routes. Choose Step gate for Route 1 and set Amount to +100%. For Route 2 also choose Step gate, set Gain CV to Step velocity and set Amount to −45%. Return to the envelope controls. Choose Route 1 for Amp trigger and Route 2 for Filter trigger. Play a sequence in Independent and CV only while holding a chord. The chord supplies the pitches and the steps supply the rhythm. Lowering the Route 2 amount reduces the number of accents.

The [Matriarch manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf#page=28) describes replacing the keyboard gate. Bentriarch treats 0–8 V as a unit range and triggers above 2.3/8. At −45% the velocity must exceed 93 on a 127-point scale. A silent patch still replaces the keyboard. Select Keyboard in the menu to reconnect it. In host automation each new trigger route overrides the corresponding original selector. Set the route to Direct to return to that selector. Existing projects load with both overrides off.

[Flare](../build/Bentriarch-Flare.zip) includes two 128 BPM presets and one chord MIDI file. Use a new instance because presets replace the pattern bank. At 3.75 seconds the comparison repeats the same chords with the gates connected. Steps 1, 4, 9, 12 and 14 carry filter accents. Step 12 plays twice. The [host measurements](../evidence/gate-routes.txt) use zero-based indices. Both blind comparisons use Bentriarch.

## Sequencer ties

In Arp choose a sequence, press Record and enter a note. Tap Tie before the next note or chord. Tap it again to cancel. A rest cancels a pending tie. In mono, overlap keys to record linked notes directly. In two or four voices, overlapping keys still enter a chord. Shift-click Tie to copy and sustain the last step without repeating its ratchets. Outside recording a normal click also extends the last step. Existing hold steps retain their original encoding.

Set Single trigger, enable Legato glide and set Glide to 105 ms. Listen for the octave rise and return in [Slip](../build/Slip-808.wav). At 3.75 seconds the second pass ties steps 4, 5, 15, 24 and 25 to the preceding step. The five transitions use the same notes and tempo as the first pass. A second render sets glide time to zero to check that each slide responds. The [offline ABX player](../build/Slip-Beat-ABX.html) compares two software performances. Neither side contains a hardware recording.

[Tests](../evidence/sequence-ties.txt) include gate timing, MIDI event order at 48 kHz and audio recall at three sample rates. The timed slide test uses forward playback. Reverse traversal and randomized order have no hardware comparison. [Matriarch manual, page 48](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf#page=48)

## Sequence playback options

Run `bash qa-sequence-modes.sh /path/to/Bentriarch.vst3` after building PluginCheck and the Atlanta stems. [Tests](../evidence/sequence-modes.txt) use Moog global settings 2.6, 2.9 and 4.7 as the reference. The switches default off, preserving previous playback. The following interpretations need physical verification.

- **Resume** resumes at the next step, including rests. The new key supplies transposition. A fresh trigger starts immediately on the internal clock or waits for an external edge. Panic, Run off and changing the keyboard mode clear the saved position. Independent sequences run continuously, so Resume is disabled. This does not implement global setting 2.7 for master clock phase.
- **Queue** applies between running sequence slots. Selecting the current slot cancels a pending change. Otherwise the latest selection wins. The display shows the selected slot and identifies the playing slot. A cycle in forward or random mode lasts the stored step count. Forward/back traverses both directions, counting the endpoint repeat setting. Stopping, entering record or changing keyboard mode ends the wait. The pending position is live transport state. Reloading a project starts at the selected pattern.
- **No repeats** compares the stored pitches of adjacent random steps. Reordered chords count as the same chord. A programmed rest clears the comparison and a tie retains it. A bounded scan finds a different playable step when possible. Identical patterns can still repeat. Ratchets within one step stay intact. Transposition changes and partially overlapping chords may still repeat individual notes.

The native tests cover cycle lengths and switch timing under both clocks, panic with a selection pending, and duplicate notes in different slots. The host checks real notes and silences in the VST3 at 44.1, 48 and 96 kHz. The [listening pack](../build/Bentriarch-Resume.zip) contains a copy of Underpass and a new MIDI phrase. The [archive check](../evidence/resume-beat.txt) renders both variants at 256 frames and compares the exported stems after the same end fade and a single gain adjustment. No Matriarch audio was used.

## Keyboard and sequencer outputs

Run `bash qa-mirror.sh /path/to/0.35/Bentriarch.vst3 /path/to/current/Bentriarch.vst3` after building PluginCheck and the Atlanta stems. The 0.35 bundle needs its Factory sounds folder alongside it. [Measurements](../evidence/mirror.txt) cover controllers, source routing, old projects and voice release.

The CV page accepts all host MIDI channels or any one channel. The local editor keyboard bypasses the channel filter. Changing the channel releases held and sustained keys and clears expression, wheel, pressure and bend. Independent playback continues. The filter acts on the channel the host actually delivers, so an upstream channel remap will affect selection.

The selector on More routes implements both directions of the manual's mirroring settings. It affects the six utility rows, including their gain and audio paths. Envelope keyboard triggers, mod wheel, pressure, expression, the modulation matrix, step clock and direct note generation are unchanged.

| Choice | Idle | Playing |
|---|---|---|
| Separate | Independent keyboard and step outputs | Independent keyboard and step outputs |
| Keys to steps | Keyboard feeds both sets | Separate |
| Steps to keys | Separate | Pattern feeds both sets |
| Follow active | Keyboard feeds both sets | Pattern feeds both sets |
| Legacy CV | Key sources follow engine voice state | Key sources follow engine voice state |

Settings 5.1 and 5.2 describe pitch, gate and velocity. They do not fully specify timing. In this implementation key pitch and velocity follow the newest retained key, return to the previous key on release and hold their last value with gate low. Hold and sustain retain keys. An empty slot or waiting for the first external edge counts as idle. A programmed rest, a closed gate between steps and a running CV-only sequence count as playback. No output voltage calibration or physical test is implied.

The [split demo](../evidence/mirror-beat.txt) sends the same two-channel MIDI to two plugin instances and compares both against isolated MIDI. The pad uses key gate and key pitch at the two cutoff inputs. Follow active switches those inputs to the sequence without changing the played chords. Two complete mixes and two solo renders are matched to within 0.1 LU for listening.

## Master clock output and key timing

Run `bash qa-clock-out.sh /path/to/0.36/Bentriarch.vst3 /path/to/current/Bentriarch.vst3` after building PluginCheck and running package-mac.sh. Keep the previous Factory sounds folder next to the previous bundle. [Clock results](../evidence/clock-output.txt) and [listening results](../evidence/grid-beat.txt) are software controls.

- Clock Out is the last optional stereo output. It sends identical unipolar 0.8 pulses on both sides, separate from the six audio taps. Route one side at unity to a clock input. Keep both out of monitors and the master mix. This signal has no calibrated physical voltage. It carries no MIDI events.
- At 4 PPQN a quarter note produces four pulses. The choices are 1 to 12, 24 and 48. Clock Out follows the tapped or host tempo regardless of Division and swing. Free rate treats a step as one sixteenth. The CV source Step clock retains its existing per-step behavior.
- Always send keeps the internal pulse train going while the arpeggiator is idle. Playing only gates pulses to pattern playback. An external clock supplies the timing when selected. The first received pulse starts the output. A second pulse is needed to measure an interval before higher output rates can interpolate. Missing subdivisions during acquisition are skipped. With Step advance, a received pulse spans one selected division. Pulses are nominally 2 ms, shortened at high rates to preserve a low gap.
- Lock keys to grid waits for an internal step boundary after a phrase starts. Its grid runs from audio processing start and follows tempo. It does not seek to DAW song position. Off starts a new phrase immediately and resets the internal clock. Bentriarch defaults to immediate for compatibility. Matriarch setting 2.7 defaults to waiting. An external input still controls external timing.
- At each of three rates the native tests cover 15 input choices by 14 outputs, missing pulses, five internal tempos and swung key starts. The VST3 host routes the last bus while all intermediate outputs are disabled, sends its left channel to a second instance and checks the resulting notes. A different run enables every stereo output. No physical clock or FL Studio test is implied.
- In the listening pack, the same chords arrive half a sixteenth early at 128 BPM. Steps has 56% swing, so the demo explicitly selects 50%. The renderer sets the normalized tap value and verifies 128 BPM because host text conversion can select 128.1. The archive check replays both solo parts at 256 frames and verifies the blind tests against the exported audio.

## MIDI note output

Both outputs are opt-in under I/O. Send keys forwards accepted keyboard strikes and the final physical release of each pitch. The receiver handles its own sustain. Send arp / seq follows generated notes, including ratchets, ties and rests, even in CV only. A shared pitch retriggers and stays on until both sources release it. A channel change releases notes on the previous channel. Held keys need a fresh strike. The new channel picks up active generated notes. Up to 960 attacks per block leave space for note-offs within the JUCE VST3 limit of 2048 events. The host must continue processing to receive the final releases.

From the project root set `plugin` to the extracted Bentriarch.vst3 path beside Factory sounds.

```sh
check=build/PluginCheck_artefacts/Release/PluginCheck
"$check" "$plugin" sequence-seeds
"$check" "$plugin" midi-out
build/qa/venv/bin/python midi_out_beat.py "$plugin"
build/qa/venv/bin/python test_relay_pack.py "$plugin"
```

[Host checks](../MidiOutCheck.h) feed a second instance and compare note offsets at 127 and 512 frames. The independent sequence test uses Afterglow to isolate local silence. Live keyboard notes still play through the internal voice. [Relay](../midi_out_beat.py) checks both sequence captures against the score at 48 kHz and saves one MIDI tick per sample at 128 BPM. [Archive replay](../test_relay_pack.py) uses a third buffer size and verifies the blind listening audio against the WAVs. These are software comparisons. [Results](../evidence/midi-output.txt)

## Keyboard expression

Mod → Key curve acts once on incoming nonzero strikes before keyboard CV, expression, MIDI sends, arpeggiation and recording. Captured sequence velocities remain fixed. At normalized velocity x, Linear uses x, Base uses x + (x − 0.5)x(1 − x), Hard uses x² and Soft uses x(2 − x). Round to the nearest MIDI velocity in 1–127. Zero still releases. The manual names the choices without giving measured curves. Linear preserves earlier projects. Hardware defaults to Base.

I/O → Send wheels forwards 14-bit pitch bend and 7-bit CC1 on the output channel via VST3 legacy controller events. It starts off. The host must pass these events. The plugin sends neutral values for displaced wheels before changing channels or disabling the route. A new gesture is needed on the new channel. Wheel and note attacks share a budget of 960 per block to reserve room for note releases.

Run these commands with the packaged plugin path after building PluginCheck.

```sh
check=build/PluginCheck_artefacts/Release/PluginCheck
"$check" "$plugin" sequence-seeds
"$check" "$plugin" midi-out
"$check" "$plugin" velocity-seeds
build/qa/venv/bin/python touch_beat.py "$plugin"
build/qa/venv/bin/python touch_beat.py "$plugin" --replay
```

[Host tests](../MidiOutCheck.h) sweep 127 velocities per curve across three sample rates and two block sizes. [Native recording](../SequenceCheck.h) checks that velocity 64 recorded on Hard produces 32 on the keyboard CV and stored step, then plays back as 32 after switching to Soft. [Touch](../touch_beat.py) independently computes input velocities and compares them through a Linear preset against the same phrase through each curve. The archive test checks both blind pages and replays the MIDI and presets at 256 frames. [Results](../evidence/expression.txt)

## Sequence program changes

The Pattern control still selects Arpeggio or any of 12 sequence slots. For program changes, raw MIDI 0–11 selects populated slots 1–12 on the listening channel. Host programs 1–12 do the same. The additional host entry Arpeggio distinguishes the idle selection from Sequence 1. Raw MIDI values 12–127 are ignored. Host program choices have no MIDI channel. Hosts that convert MIDI into program selections determine the conversion and timing. Empty slots and changes during recording are ignored. Run, the sound and the current keyboard mode stay under their existing controls.

With Send programs enabled, selecting a saved sequence via the editor or Pattern automation sends on the MIDI OUT channel. A pending selection waits until the actual change. On that frame an old pattern releases, the program change goes out and the new pattern attacks. Incoming program changes and project recall do not echo. Keep the receiver out of the return path.

```sh
check=build/PluginCheck_artefacts/Release/PluginCheck
"$check" "$plugin" sequence-seeds
"$check" "$plugin" programs
build/qa/venv/bin/python switch_beat.py "$plugin"
build/qa/venv/bin/python switch_beat.py "$plugin" --replay
```

[Native tests](../SequenceCheck.h) exercise all twelve slots, input filtering, recording protection, range and panel binding. [VST3 tests](../ProgramCheck.h) check the host list, a raw program event at sample 43, send and receive switches, state recall and queued output order. [Switch](../switch_beat.py) sends a single early change via Pedalboard. It compares against disabled reception and an independent change exactly on the downbeat. Audio may take several samples to diverge from a different pitch. The on-beat control must match the entire queued render exactly. [Results](../evidence/programs.txt)

## Tuning tables

In Mix, select a user slot and load one framed MIDI Tuning Standard message from a .syx file. File import targets the selected slot regardless of the message program number. Save the project or a VST3 preset to retain the bank. A full preset replaces all scales, including when the preset predates tuning support. Reset clears the current user table and the live octave offsets. Table 0 itself cannot be overwritten.

The [Moog manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) gives keyboard access to tables 0–28 in setting 4.6, describes the supported message types on p. 70 and specifies 0–32 for RPN 3. The global parameter list separately gives 0–31. Bentriarch exposes 0–32 in both the editor and MIDI. It stores one shared tuning per instance, with the bank saved per project. This is an implementation choice. No physical unit has been checked.

[Message formats](https://musescore.org/sites/musescore.org/files/2018-06/midituning.pdf) and [parser](../Tuning.h) cover bulk 1 and 4, individual notes 2 and 7, octave dumps 5 and 6, and octave offsets 8 and 9. Banked messages accept bank 0. Device IDs are accepted on the routed input. Live offsets replace previous offsets and apply on top of the selected table. The selected input channel must be included in the channel mask, or any valid channel when listening on All. Real-time changes reach sounding keys. Non-real-time messages affect future strikes. RPN 3 uses CC101 = 0, CC100 = 3 and CC6 = table. Single-note files retain unspecified keys. The reserved all-127 pitch leaves a key untouched. Dump checksums are verified except for original type 1, where the specification allows differing conventions. Raw key numbers still drive MIDI output and keyboard pitch CV. The local oscillator glide follows tuned pitch.

```sh
clang++ -std=c++20 -O1 -fsanitize=address,undefined tuning_test.cpp -o build/tune-check
build/tune-check
check=build/PluginCheck_artefacts/Release/PluginCheck
"$check" "$plugin" sequence-seeds
"$check" "$plugin" tuning
build/qa/venv/bin/python scale_beat.py "$plugin"
build/qa/venv/bin/python scale_beat.py "$plugin" --replay
```

[Engine tests](../tuning_test.cpp) cover the formats, protected slots, masks, malformed data, four voices and glide. [Editor tests](../SequenceCheck.h) load the octave file through the same import function as the button and save a Glass preset. [Host tests](../TuningCheck.h) measure A4 before and during a live retune and after restoring state at three rates and two buffer sizes. In the local Pedalboard test a live SysEx attempt left the pitch at 440 Hz. The JUCE host passed it. [Neutral](../scale_beat.py) independently verifies stored tuning through Pedalboard and checks both blind files plus archive playback. [Evidence](../evidence/scales.txt)

## Panel controller messages

In I/O, select Send 7 bit or Send 14 bit on the source. Match it with Read on a receiver. Both start off. Choose the output channel in I/O and the listening channel in CV. Route MIDI in one direction. The send takes a silent baseline on enable, channel change, resolution change and project recall. Movement on the editor or automation transmits changed positions. Host support for VST3 controller events varies.

The [Moog manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) lists the filter in section 4.8, controller numbers on pp. 74–75 and output precision in the global parameter list. The [mapping](../PanelCC.h) encodes normalized panel travel. Knob tapers and endpoints are Bentriarch's own. Control position is sampled once per host block, with the final received value applied to the whole block. Received positions are excluded from that block's send. In 14-bit mode send the coarse controller first, then the fine controller. Read keeps the most recent halves per channel and waits for both before applying the first value.

| Continuous knobs in both directions | Coarse CC | Fine CC |
|---|---|---|
| Main modulation rate, glide, arp rate, noise high pass | 3, 5, 8, 9 | 35, 37, 40, 41 |
| Delay time and spacing, swing, arp gate | 12–15 | 44–47 |
| Oscillator 2, 3 and 4 tuning | 16–18 | 48–50 |

The output also sends glide enabled, Hold and Run (65, 69, 73), oscillator ranges (74–77), master and follower sync (80–83), glide type, gated glide and legato (85–87), ping pong and delay sync (88–89), square polarity (90), arp mode, order and range or bank (91–93), voice mode and multi-trigger (94–95). The extra 32-foot oscillator range is omitted. CC84 note ties and CC105 keyboard octave are outside this mapping. Send wheels still controls CC1 separately. Read accepts the continuous knobs and the 16 switches described below. Incoming arp mode commands cannot arm recording.

```sh
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" panel-cc
build/qa/venv/bin/python test_panel_receive.py "$plugin"
build/qa/venv/bin/python panel_beat.py "$plugin"
build/qa/venv/bin/python panel_beat.py "$plugin" --replay
```

[Host checks](../PanelCheck.h) compare real VST3 messages and two linked instances against direct automation. [Independent reception](../test_panel_receive.py) checks all 11 knob positions on channels 1 and 16. [Fine](../panel_beat.py) records CC16 at 64 for the coarse pass and adds CC48 at 6 for the fine pass. At a ±1200-cent span the two positions round to +9 and +1 cents. Both are checked against direct parameter input and replayed from the archive. [Results](../evidence/panel-cc.txt)

## Virtual MIDI clock

Open I/O. Each direction offers Off, Clock and Clock + Run. The last mode adds MIDI Start and Stop. Both start Off so old projects keep their tempo source. The Matriarch manual lists Clock + Run as the default for globals 1.5 and 1.6. The Mac plugin creates a separate virtual port for each enabled direction. Look for Bentriarch Clock followed by the instance ID and In or Out. Reconnect after reopening a project. Route in one direction to avoid a feedback loop.

Clock uses 24 pulses per quarter note. The PPQN menu above the MIDI controls applies to the audio Clock Out pair. Always send also applies to MIDI output. An audio Step input overrides MIDI timing and a Run gate overrides transport commands. With Clock input enabled, a pattern waits for incoming ticks. Start resets the pattern at the next tick. Clock mode alone ignores transport. Choose Off for internal or host timing. The host must keep processing audio. Offline bounce uses internal or host timing. Record a live pass to preserve external timing.

Use an otherwise idle Mac with no other instances creating virtual clock ports during discovery. Run the steps below after generating the Atlanta stems with package-mac.sh. Run pluginval separately since its parameter tests can create additional ports.

```sh
check=build/PluginCheck_artefacts/Release/PluginCheck
plugin=build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3
"$check" "$plugin" sequence-seeds
"$check" "$plugin" midi-clock
"$check" "$plugin" clock-beat
build/qa/venv/bin/python clock_beat.py
```

The host test loads Trace at 48 kHz and 240 frames. It checks six clocks per sixteenth, Stop, restart at the first note, clock-only behavior, 24 transmitted pulses over one second of rendered 60 BPM audio, offline suppression and port removal. Device lists refresh asynchronously. The second test sends 192 pulses through a Mac port at 128 BPM with Start at ticks 0 and 96 and Stop at tick 72. It checks the notes around the gap, then compares bass level and matched full mixes. A blind trial compares two Bentriarch modes. No physical reference is included.

Input timing uses callback arrival times with one block of buffering. Output runs on a separate thread. System scheduling affects timing and capture files vary across runs. Tests establish message handling and note behavior. They do not establish hardware jitter, DAW latency compensation or physical cable performance.

## Chord release

In Mix, Release chord starts on in new patches. Pre-0.44 projects and their comparison states keep it off. Previously a group of MIDI note-offs at one sample could leave the last processed pitch ringing alone. The engine now saves pitch, glide, oscillator assignments and the mixer gate countdowns at the first lift. If every key lifts before the next sample, those oscillators follow the shared release envelope. A new note, voice mode change or allocation change ends the group. Partial releases still apply their own gate hold, unison update and stolen-note restoration policies. The engine has no added timing window.

The [results](../evidence/chord-release.txt) include every release permutation for the tested chords in mono, duo and four-note modes with zero to two steals, all 11 allocation policies, and a check on the next attack. The host test reverses release order at 44.1, 48 and 96 kHz and isolates each oscillator in a separate pass. CC64 may arrive at a block boundary in this host. When aligned to that boundary, the sustain release matches direct note-offs sample for sample.

Run from the project directory with the extracted VST3 path in the plugin variable. The listening comparison requires the packaged Dusk detuned preset alongside the plugin and the Atlanta stems generated by package-mac.sh.

```sh
python3 reference_clips.py
build/qa/venv/bin/python test_chord_release.py "$plugin"
build/qa/venv/bin/python chord_probe.py build/release-probe --software "$plugin"
build/qa/venv/bin/python release_beat.py "$plugin"
```

For a physical comparison, follow Chord release.txt in the [reference kit](../build/Bentriarch-Reference.zip). Keep the four time-aligned solo takes separate and run `build/qa/venv/bin/python chord_probe.py /path/to/takes`. The six columns measure the fifth-key steal, simultaneous release tail, second steal, early fifth-key lift, second tail and pedal tail. A dash indicates a quiet window and a question mark indicates uncertain pitch. The decoder uses the left channel of stereo captures. Record MIDI transport, firmware and oscillator settings. Serial MIDI delivery can separate nominally simultaneous events. These tests identify sounding pitches and do not estimate sound similarity.

## Mixer DC coupling

Use the extracted plugin and the Apple Silicon host. The comparison also needs the packaged preset and MIDI and the Atlanta stems built by package-mac.sh.

```sh
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" mixer-dc
build/qa/venv/bin/python test_bias_host.py "$plugin"
build/qa/venv/bin/python bias_beat.py "$plugin"
```

[Results](../evidence/mixer-dc.txt) include both mixer tap channels and both stereo outputs at 44.1, 48 and 96 kHz. The host drives the first mixer input with ±0.75 through a utility and switches the coupling and transfer curve. Tap measurements invert the VST3 bus scaling of 0.25. The largest step on initial connection is reported separately from subsequent switches. Each half-second interval uses its last 50 ms to check DC rejection. The 127-frame host uses 4x utility processing and the 512-frame host uses 1x. Engine tests cover each rate at both quality settings.

The harmonic check measures a 220 Hz sine through the asymmetric curve with a constant voltage patched to Noise. A separate routing test feeds the mixer back to Pitch 1 and measures Osc 1 through VCA 1. The Bias comparison uses bars three and four of Asymmetric 808 with half a second of pre-roll removed. It verifies identical 127- and 512-frame renders across state recall before matching loudness. The measurements validate software behavior. They do not determine the physical taper, voltage scale or clipping thresholds.

## Oscillator wave outputs and utility modulation

**Audio → Free-running wave outputs** bypasses the amp envelope on the optional Osc 1 + 2 and Osc 3 + 4 stereo buses. The odd oscillator is on the left. The even oscillator is on the right. Use a separate modulation destination and check the routing before enabling continuous audio. The switch starts off. Mixer levels do not control the buses. The internal wave signals already run before the amp envelope and remain independent of this switch. Host suspension can interrupt continuous output.

The FM source and PWM source menus now offer Atten 1–3 and Route 1–3. Configure the selected row on CV. A row can feed multiple oscillator inputs alongside its existing audio and CV destinations. Patching Atten 1 to any oscillator breaks its default feed to Atten 2, even at zero modulation depth. Selecting an ordinary source in the Audio menu removes the utility connection. The host sees a separate utility selector per jack so existing source automation retains its original index range. A utility overrides the direct selector until the utility returns to Direct.

The oscillator loop samples wave inputs from the preceding oversample, multiplies by the row gain and limits the result to ±1. Other signals use the current host frame. The CV page's 4x audio switch governs the eleven audio replacement destinations. FM and PWM run at the oscillator processing rate. FM removes sustained offsets. PWM passes offsets to Square and Pulse. Follow FM uses the signal before FM's low-frequency rejection. Extreme feedback and sidebands can alias.

**Chime** uses Glass with Osc 2 as Attenuator 1 input, Filter env as Gain CV and Amount at zero. On Audio, choose Atten 1 for the first oscillator's FM source and set Linear FM to 800 Hz. Shorten the filter decay to shorten the metallic attack. [Download the preset pair](../build/Bentriarch-Chime.zip). Both presets replace the current sequence bank.

```sh
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" waves
build/qa/venv/bin/python test_wave_host.py "$plugin"
build/qa/venv/bin/python wave_beat.py "$plugin"
```

Use the extracted VST3. The listening test also uses the packaged Glass preset and locally generated Atlanta stems. [Measurements](../evidence/wave-patch.txt) include oscillator octave order before, during and after a note, default gate closure, muted mixer isolation, six unity-route comparisons, feedback switching, state recall, matched loudness and blind playback checks. These compare software patches. No hardware recording is involved.

## Filter self-oscillation

Flow → Res boost raises feedback on both filters. It defaults off. At full boost the model crosses its small-signal threshold at 80% resonance. A tiny excitation after input selection lets the loop start even with Silent patched. Low notes can take several hundred milliseconds to develop from rest. The threshold, buildup time and pitch error are software characteristics. A matched hardware recording is still needed.

Run qa-mac.sh with the plugin ZIP. The sanitizer test measures steady pitch at octave steps from 110 to 3520 Hz at three sample rates, brackets onset at 1 kHz with 78% and 84% resonance and sweeps cutoff under overdrive. The VST3 test plays three notes per topology with full tracking and checks state recall, block sizes and independent stereo spacing. It compares pitch to the requested cutoff. The linear research model stays below the instability threshold even with Wide filter enabled.

Run build/qa/venv/bin/python resonance_beat.py with the extracted VST3 path after building the Atlanta stems. Solo and Halo use identical MIDI, silent filter inputs and independent resonance in parallel mode. Only the high-pass resonance changes. Both the lead and the mix have offline blind trials. These compare two software sounds.

## Initial voice allocation

The VST3 starts in Four notes with Reset. Choose Stack all in Flow to restore the previous behavior. Older state chunks without allocation use Stack all, including their comparison scenes. Existing saved choices take precedence. For Drone or an external amp gate before the first key, the engine opens the first group (one oscillator in Four notes, two in Duo, four in Mono). This idle grouping is a software choice.

Run qa-mac.sh with the ZIP. test_reset_host.py isolates each mixer channel, checks 100 note windows across three modes, checks the fifth pitch on oscillator 1 and compares 127-sample playback with 512-sample playback after state reload. It also checks initial Drone without MIDI. repeat_mode_test.cpp exercises redundant voice-mode messages across ten policies. The native test uses four overlapping notes for oscillator, FM, PWM and sync checks so every oscillator participates.

After rendering the Atlanta stems run build/qa/venv/bin/python rotation_beat.py with the extracted plugin path. Both presets share the same settings except Voice allocation. Their nested notes reveal the order in which the four waveforms enter. These blind comparisons cover two software settings.

## Adjustable mixer taper

Run qa-mac.sh with the Apple Silicon ZIP. The bench checks the power law, saturation onset, second harmonic and live changes. The early-taps host mode captures five training takes, five repeats, four intermediate positions and ten two-input tests per rate. test_taper_taps.py fits the training takes and checks the held-out audio. The host also verifies Taper visibility and parameter binding. test_mixer_abx.py includes 60% level comparisons at 48 and 96 kHz. Run build/qa/venv/bin/python taper_beat.py with the extracted VST3 path after generating the Atlanta stems to rebuild the blind 808 comparison.

## Parallel audio and CV routing

In CV set the source and amount on an attenuator or one of the three additional routes. Open Mults at the bottom right. Each row has four interchangeable sockets. Pick the source by row name, then choose destinations. CV VCA 1 controls gain while Audio VCA 1 replaces the audio input. Back returns to the page you came from.

- Split one source three ways, send two sources to two destinations or combine three into one. A row may feed both mults and its direct output at once. Repeating the same source and destination counts once. The sums use the normal destination limits and preserve polarity.
- A destination alone leaves its normal feed intact. Connect a source set to zero to silence an audio input. Choosing Atten 1 as a source breaks its normal feed to Atten 2 even with no destination. Remove that source to restore the feed if no other tap is present.
- Both mults start empty. The plugin saves the eight sockets in the patch. Mults use digital sums with the existing utility oversampling and CV smoothing. They cannot connect directly to one another. A physical passive mult can also change levels through electrical loading.

Run qa-mac.sh on the plugin ZIP. The sanitizer test checks 168 source and destination combinations at both quality settings. test_mult_host.py compares a stereo split and a three-source sum with direct routing, checks silence and verifies socket recall across 127 and 512 sample buffers. The native check navigates both CV pages and exercises every menu choice.

Run build/qa/venv/bin/python mult_beat.py with the extracted VST3 after rendering Atlanta stems. Prism and Glass direct share every parameter except the mult sockets. The script checks each mult changes the sound independently, disconnecting both restores the original samples and replaying the preset at another block size gives identical audio.

## Independent delay tap

In Flow, tap at least three quarter notes 200–2000 ms apart. Two successive intervals must agree within 20%. The estimate averages the first four intervals and then weights each new one by a quarter. A tempo change outside tolerance starts a new estimate. Tapping from Free selects a quarter note on the right. Tapping while synced keeps the current divisions. The source menu offers Delay tap, which restores the saved tempo. Selecting another source turns the independent override off. Free bypasses sync. The original source automation still spans Host, Arp / Tap and both external inputs.

Long extends host-synced times to three seconds. Arp, independent tap and external clocks already have that limit. In free timing, including while waiting for a clock, positive Time CV in Long mode adds up to 2220 ms. Negative CV still subtracts up to 300 ms. With Long off, free CV keeps its original ±300 ms range and 780 ms ceiling. Long shows the modulated target times. The read heads glide toward these targets. The physical delay's clock, noise and compander are still uncalibrated.

Run qa-mac.sh on the Mac ZIP. The native slow-delay test supplies 60 BPM and compares capped, extended and independent timing. test_delay_tap.py measures the wet channels at three sample rates, compares state reloads across 127 and 512 frames, and checks that the dry arpeggiator is unchanged. delay_test.cpp tests the clock and delay buffer under sanitizers.

Run build/qa/venv/bin/python delay_tap_beat.py with the extracted VST3 path after rendering the Atlanta stems. Relay compares the same Steps patch with only Independent delay tap switched. Both blind trials use software recordings.

## Clocked stereo delay

In Flow → Stereo Delay choose BBD bright or BBD dark. Selecting Classic, Bright or Dark turns the clocked lines off. For DAW automation, Bucket delay overrides Delay circuit until Bucket delay returns to Off. Older projects start with this override off.

Each channel uses 4096 effective clock slots, compression before the line and expansion after it. The slot count, filter curves and envelope timing are modeling choices. Slower clocks reduce treble and may produce aliasing. Clock leakage and circuit noise remain unmodeled. At 48 kHz, the bright model attenuated a 3 kHz tone by 2.61 dB at 75 ms and 18.03 dB at 375 ms. The dark model gave 9.17 and 32.75 dB respectively. These are [software measurements](../evidence/bucket-delay.txt).

Run the following from the project root with the QA environment installed.

```sh
plugin=build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3
python=build/qa/venv/bin/python
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined bucket_test.cpp -o build/bucket-test
build/bucket-test
"$python" test_bucket_host.py "$plugin"
"$python" test_delay_reference.py "$plugin"
"$python" bucket_beat.py "$plugin"
```

For a physical comparison follow Delay test.txt in the [reference kit](../build/Bentriarch-Reference.zip). Play three-A3.mid at 120 BPM, with 375 ms delay, centered spacing and zero feedback. Record the entire ten seconds twice at the same gain in 24-bit stereo at 48 or 96 kHz. Save the fully dry and wet passes as Delay-dry.wav and Delay-wet.wav. Use a fresh output directory for each trial.

```sh
"$python" delay_reference.py /path/to/takes "$plugin" build/new-delay-trial --mode "BBD bright" --origin hardware
```

The blind test aligns on the dry notes to preserve wet timing differences. Review both channels on all three notes for arrival time, gain and changes in treble relative to bass. These measurements include the full recording path. The automated tests use software fixtures only.

## Live voice changes

Start in Four notes with Reset. Hold C3, G3, C4 and E4, then play C5 while holding the other four keys. The top note takes the first oscillator. Switch to Reset + recall. The four pitches should stay put. Release C5 to bring back C3. Release the rest together with a long amplifier release, then switch to Duo while the chord fades. The next attack should use Duo. Repeat with Paired and Paired + recall.

Within regular allocation modes, changes affect future note events. The same applies within paired modes. Switching between those families, changing the voice count or selecting Stack all while keys are held still redistributes the chord. Once the last key lifts, the release retains the oscillator gates until another attack.

Run the engine and host tests from the project root.

```sh
clang++ -std=c++20 -O2 -fsanitize=address,undefined live_assignment_test.cpp -o build/live-assignment
build/live-assignment
build/qa/venv/bin/python test_live_assignment.py build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3
```

The host test compares the held chord against a pass with recall off. It compares the restored note and release against a pass with recall on from the start. Every sample must match the corresponding control. These comparisons cover software behavior only.

[Before and after](../build/Voice-Release.wav) plays 0.52 first and 0.53 at two seconds. Each take switches from Paired to Paired + recall at 250 ms and to Paired + update one second into the take. The gain is identical so the missing tail is audible. Rebuild with the two extracted plug-ins in order.

```sh
build/qa/venv/bin/python compare_assignment.py /path/to/0.52/Bentriarch.vst3 /path/to/0.53/Bentriarch.vst3
```

## Utility clocks and gates

[Lilt](../build/Lilt-Beat.wav) compares straight sixteenths and triplets on a 128 BPM beat. The second pass starts at 3.75 seconds. Use a fresh instance when loading the [presets](../build/Bentriarch-Lilt.zip) because they include sequence data.

1. In Mod set Aux rate to 6.4 Hz. This gives three pulses per beat at 128 BPM. The oscillator runs freely and stays at this rate if host tempo changes.
2. In CV → More routes, set Route 1 input to Aux square and Amount to 100%. Leave the destination unpatched. Select Route 1 in Step clock and choose One step. Enable the arpeggiator and hold a chord.
3. In Flow set the right division to Dotted 1/4, left to 1/4 and Clock source to Route 1. The delay measures a quarter note from two rising edges, so the left echo waits about 156 ms and the right about 234 ms.
4. Change the clock source back to Arp / Tap and Step clock to Internal to disconnect. A patched row with zero amount still occupies its jack.

LFO sync, Step clock, Step reset and Run gate are in CV → More routes. Select any attenuator or route in their source menus. The same six choices appear in the Flow clock menu when a delay division is selected. A row can drive multiple inputs and retain its own CV and audio destinations. Taking Atten 1 to a clock input disconnects its normal feed to Atten 2. The utility connections read the preceding sample. A high reset repeats the first step. The run gate switches on above 0.36 and off below 0.10. Step clock overrides MIDI timing while patched. One step advances on a rising edge, while PPQN modes derive a tempo.

For host automation the five utility selectors override the existing parameters. Choose Direct to hear the original parameter again. Selecting a direct source in the editor clears the override. Three steady taps also switch the delay back to its own clock. Turning off delay sync leaves the source selection saved.

```sh
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined clock_route_test.cpp -o build/clock-route
build/clock-route
build/qa/venv/bin/python test_clock_routes.py /path/to/Bentriarch.vst3
build/qa/venv/bin/python delay_tap_beat.py /path/to/Bentriarch.vst3 --pulse
```

The last command uses the extracted factory sounds beside the plug-in and the existing Atlanta stems in build/atlanta. [Results](../evidence/clock-routes.txt) are software checks only.

## Repeat listening test

The [software example](../build/Repeat-055-final/Listen.zip) uses a saw oscillator with deliberately different tuning on each pass. Extract the ZIP and open the three numbered HTML pages in order. Each contains 12 ABX trials. Save every result and keep the monitoring chain fixed. The files stay local. The [test log](../evidence/repeat-listening.txt) contains synthetic score checks only.

For a physical test, use three-A3.mid from the [recording kit](../build/Bentriarch-Reference.zip). Capture three independent ten-second PCM24 stereo files with identical settings and one fixed input gain. Keep the full silence between notes. Use 48 or 96 kHz. Note firmware, warm-up, panel settings, cabling, clock and interface. Record the passes in order and use a new output directory for every test. Pick Saw, Square, Triangle or Pulse to match the patch.

```sh
python=build/qa/venv/bin/python
plugin=build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3
"$python" repeat_abx.py Saw-A.wav Saw-B.wav Saw-C.wav "$plugin" Saw build/Saw-session --origin hardware
python3 score_repeat.py build/Saw-session /path/to/results/Bentriarch-*.json
```

Use --origin software when testing software renders. The origin is a declaration. The program cannot authenticate the recording chain. Only use authorized material. The listening ZIP embeds the recordings. Keep Private.json away from listeners until every page has a saved result. The scoring command accepts one complete set from a single listener, in any file order.

- Pass A supplies the median pitch of three notes. The analyzer measures the phase of the A3 fundamental over seven 100 ms windows away from the attack and checks both channels against a separate spectrum. Each note includes pitch in cents, the within-note pitch span and channel disagreement.
- A against B measures the audibility of differences between repeat recordings. Microphone or interface noise, phase and performance variation can all contribute. A high repeat score warrants checking the setup.
- Pass C is reserved for comparison against the stock instrument and a fresh render with Fine Tune adjusted from A. The tool allows one refinement against A to handle small errors in the realized pitch. It omits the extra page if tuning needs no change or fails to improve the match to A. The recordings remain at their recorded pitch.
- Each page uses one stereo gain per side across its three notes. The rendered pairs must be within 0.2 LU per note with at least 1 dB of true peak headroom. One test can still reveal noise, filtering or envelope differences. The pages appear in randomized order and each trial randomizes A/B and X.
- The scorer verifies page hashes, audio IDs, playback counts and answers. It reports exact one-sided binomial probabilities and [Holm adjustments](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/p.adjust.html) across the complete set. Repeated attempts, additional patches and additional listeners fall outside that adjustment. Scores describe discrimination of these clips. They cannot establish a fidelity percentage or prove a preference.

Rebuild the software example with the QA Python environment and a fresh output directory.

```sh
"$python" test_repeat_abx.py "$plugin" --out build/new-repeat-example
```

## Morph mixer

In FX, enable Morph mixer. The switch starts off and applies to both sides. It works independently of Deep Tone and Rack on. Tone A to B already changes Drive. This switch adds the mixer circuit, taper, negative and positive limits and knee. The Mix graph shows the side you are editing.

- Between Symmetric and Asymmetric, the control blends both outputs before the filters. Only the asymmetric side supplies the saturation limits, taper and knee. The hidden settings on the symmetric side have no effect.
- Between two Asymmetric sounds, the control interpolates the four parameters before shaping the signal. Between two Symmetric sounds, the extra controls have no effect.
- Tone position is read once per host block. The engine smooths the circuit blend and curve changes. An abrupt automation jump can still create a fast change in level or colour.

[Cinder](../build/Bentriarch-Cinder.zip) pairs the same After Hours 808 with two mixer settings. Load A in a fresh instance, play Cinder.mid at 128 BPM and automate Tone A to B from zero to full over the first bar. Hold it there for the second. Each preset replaces the sequence bank. The [comparison](../build/Cinder-Beat.wav) plays the static A version first. At 3.75 seconds the two bars repeat with the sweep. This is a software comparison.

[Verification](../evidence/mixer-morph.txt) checks two-way scene recall, profile midpoint values and held bass during direction changes. The direct midpoint test compares against a fixed asymmetric profile using 2.06 taper, 0.345 and 0.755 limits and a 0.65 knee.

## Deep Tone

Open [Fathom](../build/Bentriarch-Fathom.zip) in a fresh instance. The presets replace the sequence bank. Both contain the same two sounds. Start with Fathom A, play Fathom.mid at 128 BPM and automate Tone A to B from 0 to 100% during bar one. Hold it at 100% in bar two. The [beat](../build/Fathom-Beat.wav) repeats at 3.75 seconds with that automation. The [solo](../build/Fathom-808.wav) makes the changing attack and upper harmonics easier to hear.

For your own sound, choose A, load a patch, then Copy A to B. Select B, change the filter mode and adjust the two envelopes. Enable Deep Tone on the FX page and sweep Tone A to B. The switch applies to both sides and works with the production rack bypassed. It starts off in old projects. With no saved comparison the knob stays on the selected sound.

- Both filter types run concurrently when the modes differ. The mix can take up to 6 ms to follow an abrupt change. The two VCF taps follow the same blend. Different phases can change perceived loudness. Keep an eye on the output meter.
- Attack, decay and release durations interpolate geometrically after applying each side’s extended range. A stage keeps its duration once started. Sustain follows smoothly after decay. The macro also blends filter envelope depth, key tracking, the effective second resonance, the four oscillator levels and noise.
- Pitch, waveforms, filter range, resonance boost, Ember, cables, VCA mode, delay clock and circuit, Bass Anchor, master volume and sequence remain on the selected side. Differences in those controls can still make A and B sound different at the same knob position. Use Copy before editing when you want matching endpoints.

[Results](../evidence/deep-tone.txt) cover all nine filter mode pairs, five fixed positions in both directions, project recall, held notes, macro changes and the two exported presets. On the test Mac, rendering a 3.75 second phrase at the midpoint with different filter modes took a median 0.191 seconds with Deep Tone and 0.131 seconds without it. These offline timings describe one patch. Real-time performance in FL Studio is unverified.

Run after building PluginCheck and rendering the Atlanta stems. The exported MIDI contains notes only. Host automation follows processing blocks.

```sh
plugin=build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3
python=build/qa/venv/bin/python
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" deep-tone
"$python" test_deep_tone.py "$plugin"
"$python" deep_tone_beat.py
"$python" test_fathom.py "$plugin"
```

## Panel and cable tests

[Results](../evidence/panel-motion.txt) include the native editor, factory sound recall and validation of the signed VST3. The JUCE editor is built into PluginCheck from the same source. Test mode exercises the actual socket handlers with synthetic mouse events. The capture advances the settling curve in fixed 1/60 second steps. Live playback uses elapsed time on a short-lived UI timer. No animation work runs on the audio thread. The old route stays active until mouse release. A successful move sends separate parameter gestures to the host and a single undo entry to the internal history. A host may record those gestures separately.

The panel test checks component bounds, shared cutoff, signed depth, tap and trigger states and initial clock indicators. The [frame test](../CableCheck.h) moves the Main LFO from Pitch 3 to Res 1 at −44%, moves the other end to Amp env, checks the new hit path while the lead swings and verifies undo, redo, cancellation, conflicting routes and shared sockets. For the [audio regression](../test_panel_sound.py), pass the extracted 0.61 VST3 and the new VST3 in that order. The old factory bank must be alongside the first plug-in. Each excerpt begins at the first note.

```sh
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" cable-frames
ffmpeg -framerate 60 -i build/front-frames/%03d.png -frames:v 144 -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart build/Bentriarch-Front.mp4
ffmpeg -framerate 60 -i build/cable-frames/%03d.png -vf 'pad=ceil(iw/2)*2:ceil(ih/2)*2' -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart build/Bentriarch-Repatch.mp4
```

The embedded keys, wheel, fader, dial, four pilot lamps, finish, socket and plug images are checked in. To regenerate them on this Mac, run `/Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup --python-exit-code 1 -P filter_panel.py -- --controls`. Render the six nickel plugs with the same Blender command using `-P plug_art.py` in place of `-P filter_panel.py -- --controls`. Omit `-- --controls` to render the studio study and save its Blender scene. Rebuild PluginCheck and BentriarchSynth_VST3 after changing the embedded images. PluginCheck samples the clock lens in all four states at native scale and verifies the cap stays fixed under the moving indicator. Run `build/qa/venv/bin/python test_panel_sound.py "$previous" "$plugin"` with the previous extracted bundle and the new VST3 to check audio. For keys, wheel and faders use `-P performance_art.py` without the controls flag. DIN Alternate Bold is used by the studio scene. No font files are embedded in the VST3. Check the native panel at 1× and 2×. Hold a chord and confirm the gold overlay, key depth and reduced black-key shadows. Blender is only needed when changing the artwork.

## Utility links and Ripple

Select **CV → Input** or **Gain CV → Patch sources**. Each of the three attenuators and three additional routes can receive Clock Out, any of the six utility outputs, or its own output. The three attenuators also gain the extended sources previously found only in More routes. The front panel abbreviates names to fit. **Clock** is Clock Out and **Clk S** is Step clock. The [manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) describes Clock Out on pp. 58–59 and settings 2.2 and 3.2.

A link takes precedence over a return, which takes precedence over the direct input. Choosing an ordinary source in the editor clears both overrides. Host automation can select Direct for the link to reveal the previous return. The twelve new selectors default to Direct. The existing choice ranges retain their previous automation mapping.

The engine samples Clock Out in the current frame. Each utility connection reads the preceding frame of the source row and limits it to ±1. The extra sample per link makes cycles deterministic. Connecting Atten 1 anywhere on a row breaks the normal to Atten 2, including at zero gain. Removing that connection restores the normal if no other output is patched. This design does not model electrical loading.

Run `bash qa-utility-links.sh "$previous" "$plugin"` with the extracted 0.62 VST3 and current VST3 after building PluginCheck and generating the Atlanta stems. The [results](../evidence/utility-links.txt) cover engine pulses, routing, native controls, clock buses, preset compatibility and host playback. [Ripple measurements](../evidence/ripple.txt) use the same MIDI and accompaniment with two amp trigger settings. The keyboard holds the first pass. Clock Out through Atten 1 and Route 1 retriggers the second pass while a key is held. The blind tests distinguish two software patches only.

## Staircase timing

The [Matriarch manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) describes the stepped triangle on page 36. The main modulation rate sets the triangle frequency. The arp clock samples it. The previous independent timer sampled at frame 5513 in the 44.1 kHz swing test. The correct first offbeat for the test's 62.5% split of a quarter-second pair is frame 6891.

[Engine checks](../staircase_test.cpp) compare individual clock events and sampled triangle values against integer timing references. The internal clock keeps going with no held notes. External audio and MIDI clocks wait for pulses, including after clock loss. A utility clock link adds one sample. A separate Sync input can still reset the modulation wave. Ratchets add note attacks within a step without advancing Staircase. The separate Step clock gate output is still play-gated.

[Host checks](../test_staircase_host.py) compare straight and swung filter modulation with the same instrument waiting for an external clock. Before the first offbeat the audio must match exactly. The test allows up to 0.1 ms for smoothing and filtering to produce the first different floating-point sample. This measures a signal difference, not perceptual latency. [Evidence](../evidence/staircase.txt)

[Staircase audio](../evidence/staircase-beat.txt) changes only swing between passes. The patch holds the same two chords at 128 BPM with the arp disabled, modulation at 3.2 Hz and the wheel floor at maximum. The filter moves in sixteenth notes. In the second pass the offbeats are delayed by 37.5 ms. The listening test compares two software settings. Hardware clock phases and optical indicator timing remain unmeasured.

Run `bash qa-staircase.sh "$previous" "$plugin"` with the extracted 0.63 and 0.64 bundles after building PluginCheck and the Atlanta stems.

## Plug animation

Rebuild artwork from the repository root with `blender -b --factory-startup --python-exit-code 1 -P plug_art.py` (tested with Blender 5.3). Rebuild PluginCheck and the VST3. Run `build/PluginCheck_artefacts/Release/PluginCheck /path/to/Bentriarch.vst3 cable-frames` to exercise the native editor. The checker verifies the eight rows of six embedded plugs, checks for bleed at tile boundaries and captures front and detail gestures at 60 frames per second of simulated time. Frame capture speed does not measure live redraw performance.

Run `build/qa/venv/bin/python test_panel_sound.py /path/to/0.64/Bentriarch.vst3 /path/to/0.65/Bentriarch.vst3` with the older bundle in its extracted package. This checks four preset renders for exact sample equality across versions.

## Stereo delay panel

The native editor checks in `CableCheck.h` exercise the Sync/Tap gesture handler, source selection, both clocked dials, Ping Pong with Follow Ember, layout in free and synced modes and restoration of the original millisecond controls. At 48 kHz the test counts four Time lamp rises and two independent tap lamp rises over 800 ms. It also verifies 300 ms left and 200 ms right targets and a missing utility clock. These are simulated gestures and clock snapshots.

Run `build/qa/venv/bin/python test_delay_tap.py /path/to/Bentriarch.vst3` to measure wet onsets at three sample rates. [Results](../evidence/delay-panel.txt) include the sound of the test note starting up. Compare against the targets with a 3 ms tolerance.

With the Atlanta stems and factory bank present, run `build/qa/venv/bin/python delay_tap_beat.py --ping /path/to/Bentriarch.vst3`. The [Switchback check](../evidence/switchback.txt) compares stereo and cross-channel feedback with everything else fixed. It verifies state recall, sample identity across 127 and 512 frame blocks, equality with feedback or mix at zero, loudness after WAV export and the audio embedded in the two offline ABX pages. Both sources are Bentriarch.

## Oscillator mult destinations

The [0.67 results](../evidence/mult-oscillator.txt) include sanitizer tests, the editor socket sweep, a VST3 comparison for each of eight oscillator destinations and state migration from 0.66. [Filament](../evidence/filament.txt) adds the two-mult bell example. Its ABX pages compare software patches. Each mult changes the render independently and unplugging both restores the unpatched audio sample for sample.

Use the extracted bundles with their adjacent Factory sounds folders and the Atlanta backing stems. Run these commands from the project root with `previous` and `plugin` pointing at the old and new VST3 bundles.

```sh
for test in wave_patch mult; do
  clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined "${test}_test.cpp" -o "build/fan-$test"
  "build/fan-$test"
done
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" clock-out
python=build/qa/venv/bin/python
"$python" test_mult_host.py "$plugin"
"$python" test_wave_host.py "$plugin"
"$python" test_utility_legacy.py "$previous" "$plugin"
"$python" mult_beat.py --osc "$plugin" "$(dirname "$previous")/Factory sounds"
```

All 35 original socket choices retain their normalized positions. Each socket also has an oscillator destination parameter. In automation, setting this additional parameter to Off returns control to the original socket parameter. A mult with no source leaves the oscillator input alone. A source at zero gain still occupies the input. Multiple driven rows sum before limiting to the normalized range. Existing FM and Width amounts scale the result. PWM follows the FM signal when Follow FM is selected and the PWM input has no override.

## Voice mode switches

Enable Panel CC input in I/O. Read 7 bit and Read 14 bit both use ordinary single-byte switch values. [Host checks](../evidence/panel-switches.txt) exercise CC74–77 for oscillator ranges, CC80–83 for sync, CC85–87 for glide, CC88–89 for Ping Pong and delay sync, CC90 for square polarity and CC94–95 for voice count and Multi Trig. CC89 restores the last active division or starts on a quarter note. Continuous knobs are still read once per block. Switches apply at the MIDI event offset the host provides.

The JUCE VST3 host compares a live controller event at sample 73 to a separate instance split at sample 73 with ordinary automation. The test starts with five keys down. It checks both output channels, the receiving channel filter and immediate and delayed echoes. The independent parameter test covers 12 boundary values, disabled reception and saved state.

For [Turnaround](VOICE-SWITCH.md), run these commands with an extracted 0.68 bundle beside its Factory sounds folder, the Atlanta stems and the rebuilt PluginCheck.

```sh
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" panel-cc
build/qa/venv/bin/python test_panel_receive.py "$plugin"
build/qa/venv/bin/python trill.py --switch "$plugin"
build/qa/venv/bin/python compare_switch_hosts.py "$plugin"
```

[Render measurements](../evidence/turnaround.txt) check six windows in each pass. The upper notes avoid octave and third-harmonic collisions with the lower chord. The Duo setting doubles each pitch with detuned oscillators, so the Moving pass checks all six candidate fundamentals within each window. Present pitches must lie within 18 dB of the strongest and absent pitches more than 25 dB below it. After returning to four voices, the original three fundamentals must also return within 3 dB of their opening levels.

The listening files use the JUCE host, which produced identical samples at 127 and 512 frames for all three rates. Pedalboard 0.9.26 changed audio before the first scheduled CC94 in this test. At 48 kHz the first difference fell at sample 14000 or 13851 depending on buffer size, versus 14093 for both JUCE runs. The scheduled event was at 14062.5. These figures measure the first differing output sample, including the synth response. Controller placement in FL Studio remains untested.

## HQ drive

Set `plugin` to the extracted VST3 next to Factory sounds. Build PluginCheck and generate the Atlanta stems first. Run from the project root.

```sh
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined drive_test.cpp -o build/drive-test
build/drive-test
clang++ -std=c++20 -O3 -Wall -Wextra -Werror drive_probe.cpp -o build/drive-probe
build/drive-probe >build/drive-probe.csv
build/PluginCheck_artefacts/Release/PluginCheck "$plugin" drive-taps
build/qa/venv/bin/python drive_probe.py
build/qa/venv/bin/python drive_beat.py "$plugin"
```

The engine sweep measures the mixer and main output. The VST3 test isolates the mixer and compares state replay at two buffer sizes. Kiln checks that only HQ drive differs and verifies both blind players against their WAV files.

## Filter stage listening test

After rendering the Atlanta stems, run the following from the project root.

```sh
clang++ -std=c++20 -O3 -Wall -Wextra -Werror ladder_audition.cpp -o build/ladder-audition
build/qa/venv/bin/python ladder_audition.py
```

The two offline renders use the same Dusk notes, four-times oversampling, asymmetric mixer at 5× drive, HQ drive and 0.8 resonance. The test requires exact mixer equality before filtering. Candidate 1 saturates the feedback summing node. Candidate 2 adds compression between the four stages. Each phrase gets one fixed gain adjustment before mixing with the Atlanta backing. The final WAV halves must match within 0.1 LUFS. The [measurements](../evidence/ladder-audition.txt) include the unmatched levels. At 3.75 seconds the second model begins. Neither recording comes from a physical Matriarch. This experiment leaves the VST3 on candidate 1.

## Panel proof images

PluginCheck draws the native editor at 1× and 2×. Compare [the full panel](../build/Panel-2x.png), [controls](../build/Controls-2x.png) and [keyboard](../build/Keyboard-2x.png) at 100% image scale. These renders do not test a DAW's display scaling. The editor still uses fixed layouts. Use `-P filter_panel.py -- --print-study` in Blender for the separate printed scale study.

## Shared envelope triggers

Every socket offers Filter trigger and Amp trigger. A mult with a source replaces the direct trigger selection. A source set to zero still holds the gate closed. Removing the last source or destination restores the underlying choice. Check the label below each trigger selector for an active mult. An empty mult has no effect.

When both mults drive one trigger, Bentriarch sums distinct rows and compares the result with 0.2875 once per sample. Repeated connections to the same row count once. Opposite polarities can cancel. An envelope end pulse that opens its own gate holds through attack. Direct menu choices, FM and PWM automation keep their earlier normalized ranges. Each socket adds a separate trigger selector. A nonzero trigger takes precedence over the oscillator selector, which takes precedence over the original socket selector.

The following checks run as part of `qa-mac.sh`. To run the focused tests from the repository root, set `plugin` to the extracted VST3 bundle and run

```sh
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined gate_mult_test.cpp -o build/gate-mult
build/gate-mult
build/qa/venv/bin/python test_mult_triggers.py "$plugin"
build/qa/venv/bin/python mult_beat.py --gate "$plugin"
```

Relay needs the Atlanta stems and the Factory sounds folder next to the bundle. In the first two bars the Glass-based sound plays through the direct gates. The repeat sends the keyboard gate through an auxiliary square wave into both triggers. A slower sine on the second mult feeds the filter trigger and first cutoff. [Matched listening results](../evidence/relay.txt) compare software patches only.

## Organic drift

The 0.73 Apple Silicon VST3 passed 47 SDK checks and pluginval at strictness 10. The six-second replay of each of 20 factory presets from 0.72 produced identical samples. The Mix editor test checks the switch default, placement and automation in both directions. The [engine test](../drift_test.cpp) checks ten minutes of tuning motion at three rates with address and undefined behavior sanitizers. It samples the pitch offsets every 10 ms to compare timing, range, continuity and variation between oscillators.

[Local recording checks](REFERENCE.md#sustained-level-movement) require private audio and run separately. [Test results](../evidence/drift-validation.txt)

## Shared timing

Open CV → Mults. Choose Route 1 as a source and Arp clock, LFO sync and Delay sync as destinations. Feed Route 1 from Aux square at 100%. Set a synced delay division. The arp can step from the first rising edge. Delay sync needs two pulses. Arp run is a level gate and Arp reset responds to a rising edge. Recording keeps its existing run override.

The engine sums distinct rows once per destination, including across both mults. A silent source still takes priority. Removing the last source restores the selected utility or direct input. Changes to the set of source rows invalidate the clock period. The UI keeps the original host parameter ranges by appending a separate timing choice per socket. If automated simultaneously, timing takes priority over envelope triggers, oscillator inputs and the original socket choices in that order.

[Regression results](../evidence/mult-timing.txt) · [Pendulum listening levels](../evidence/pendulum.txt). Run `build/qa/venv/bin/python mult_beat.py --timing "$PLUGIN"` after generating the Atlanta stems and factory bank. The listening test compares two software patches. The second changes both filter modulation and clock routing.

## Pedal handoffs

A [Matriarch controller discussion](https://www.reddit.com/r/moog/comments/z7uxuw) describes a piano plugin losing notes around pedal lifts. It suggests a timing test. The report does not establish a Matriarch voice-allocation rule.

The native processor starts with a sustained C3, G3, C4 and E4, then plays C3, A3, C4 and F4. The first and third pitches overlap. Send a pedal lift or [Reset All Controllers](https://midi.org/summary-of-midi-1-0-messages) one sample before the second chord, at the same sample in either order, or one sample later. Repeat on the original channel and a second channel with six allocation policies. Check all four assigned pitches after processing and the keyboard gate after release. This verifies note survival. The test does not require identical oscillator positions or envelope retriggering for different event orders.

Version 0.74 cleared tuning selection messages on CC121 but could leave a sustained fifth note sounding. Version 0.75 also clears that channel's pedal and returns bend, modulation, pressure and expression CV to Bentriarch's initial values when the channel was their last sender. The independent Hold switch remains in effect. A reset does not unload the selected tuning table.

[Results](../evidence/pedal-reset.txt) include the signed plugin test. It compares the entire stereo waveform against explicit pedal-up with the same host buffer. The one-sample boundary tests run directly on the processor because hosts can quantize controller events. Run `build/qa/venv/bin/python test_pedal_reset.py "$PLUGIN"` for the VST3 case.

## First session

Open First session in the 0.77 development ZIP. [Overpass instructions](First-session.txt) cover the listening comparison, preset import and project recall. The beat compares rack bypass with all four macros active over the same backing. The reference WAV contains only the instrument with its rack enabled. Its raw gain is preserved.

The [generator](../first_session.py) renders MIDI through the signed plugin at three sample rates. It compares original, preset and restored plugin state, then removes each macro and both modulation sources separately and checks that the audio changes. The [extraction check](../test_first_session.py) opens the packaged MIDI and preset in a fresh host process, checks settings and compares two additional block sizes to the WAV. [Results](../evidence/first-session.txt) are from Pedalboard. FL Studio project files and a physical Juno have not been tested.

## Panel control review

1. On the [previous panel](../build/Before-077.png), choosing four ranges and four waveforms required opening eight menus. The [updated panel](../build/Panel-2x.png) uses two rows of stepped rotary controls. Each current value appears under its dial. Click a dial and step with the arrow keys. Double-click restores its parameter default.
2. Change Direction, Octaves, VCA mode and Voices. Each bank displays all three positions. The active key is depressed and underlined. Full text is available on hover. The compact legends and narrow targets still need hands-on feedback at laptop scale.
3. Open Sound, Arp or Flow to see the same parameter values in the detail pages. Return to Panel and use the colour switch. The [colour view](../build/Colour-Panel-2x.png) keeps dark print on light modules.

Native checks exercise all 56 selector positions, one automation gesture per change, detail views, recalls and end stops. Screenshots alone cannot establish screen-reader support or keyboard focus in FL Studio.
