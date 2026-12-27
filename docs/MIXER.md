# Bentriarch mixer and tuning

## Organic drift

In Mix, raise Drift to 4–8 cents and hold a chord. Enable Organic drift to hear slow changes in how the oscillators beat against each other. The switch defaults off. At zero drift both positions produce identical audio for the test patch.

With Organic drift on, the four oscillators also have slightly different ramp curvature, triangle symmetry and square/pulse widths before the mixer. The shape variation rises from zero to its full amount at six cents. Above that, only pitch excursion continues to increase. The pure sine shape stays untouched. These are design choices, not measurements of a Matriarch. Saved patches with Organic drift on and positive drift will sound slightly different.

Run `build/qa/venv/bin/python clean_oscillator_test.py OLD.vst3 NEW.vst3` with the original 0.77.0 and candidate VST3 paths. The dry comparison in `build/analogcheck/Clean-AB.wav` plays the original and revised triangle, then the original and revised square, four seconds each. Both versions use Organic drift at six cents, drive at 0.52 and no rack or delay.

One shared tuning change and two independent changes per oscillator run at 32 Hz with linear interpolation between updates. A fixed seed gives repeatable renders from a fresh instance. The motion continues between notes. The knob bounds pitch excursion in cents. The two modes have different typical excursions even at equal knob values.

[Atlanta chords](../build/Drift-Keys.wav) and [beat](../build/Drift-Beat.wav) use a Dusk preset with detune zero and Drift at six cents. The second half enables Organic drift. [Blind listening](../build/Drift-Beat-ABX.html) · [Checks](../evidence/drift-audition.txt)

## HQ drive

Try **Mix → HQ drive** on bright chords at high drive. It defaults off to preserve earlier patches. Both mixer curves use the average of the clipping function along each linear input interval at four times the host rate. A 4 ms fade switches paths. Averaging can soften the top end and shifts the effective sampling point back by about one eighth of a host sample.

At 48 kHz with a 7040 Hz sine and 7× asymmetric drive, the VST3 mixer residual fell from −45.63 to −72.62 dB. The fundamental changed by −0.02 dB. The symmetric curve already measured −103.53 dB in this test. In the engine sweep, driven high saw chords showed a median 25.1 dB reduction at the mixer and 23.6 dB at the main output.

The residual compares power outside and inside ±3 Hz bands around the harmonic grid in a one-second Hann window, excluding DC. For chords the grid uses the common spacing. Leakage can contribute and aliases on the grid are missed. These tests compare software paths. Hardware calibration still requires paired recordings. [Results](../evidence/hq-drive.txt) · [Sweep](../evidence/drive-results.csv)

## Listening

[Listen to the matched comparison](../build/Mixer-and-tuning.wav). The 808 repeats at 3.75 seconds with the asymmetric mixer. The chords begin at 7.5 seconds and repeat at 15 seconds with 12 cents of random pitch variance and 4 cents of drift. The FX rack stays off throughout. The chord comparison keeps the symmetric mixer in both takes. [Measurements](../evidence/mix-demo.txt) include integrated loudness and true peak. The [mixer](../build/Mixer-ABX.html) and [tuning](../build/Tuning-ABX.html) blind sessions use only software.

## What the controls change

The [Matriarch manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) describes the mixer and level dependence on pp. 17–20, the wider frequency control when synchronized on pp. 14–15 and global settings on pp. 62–63.

- **Symmetric** preserves the original linear channel levels and tanh curve. **Asymmetric** defaults to a cubic taper on the four oscillator and noise levels before applying gain CV. It sums those signals before saturation. The Mix graph shows the static bus transfer at the displayed Drive setting. Channel levels and modulation act separately.
- **Instrument** sums the host input to mono at half the sum of left and right. It adds this signal to the mixer without consuming an oscillator channel. At zero, earlier routing is preserved. Bringing up both Instrument and a replacement input can double the same signal.
- **Noise HP** removes low frequencies from the internal noise before the mixer. Off preserves the original signal. The filter is a one-pole design with an estimated upper limit of 12 kHz. Replacing the Noise input bypasses it.
- **Variance** chooses a pitch offset at each note onset. Oscillators playing that note share its offset. A restored key retains its original offset. The generator starts from a fixed seed when the processor is prepared. Values above zero affect new notes. **Drift** adds slow independent pitch movement to each oscillator, in addition to any Ember drift.
- **Tune span** scales oscillators 2–4 over 0–24 semitones either side of unison. At zero, the tuning knobs are disabled unless sync expansion applies. Set it to 7 st for the documented hardware default. The plugin retains 12 st by default to preserve old projects. **Expand synced range** applies 24 st to active followers only. This endpoint is a design choice. The Sound panel displays effective cents. Host automation retains its original nominal ±1200 cent scale.

## Adjust the level taper

Choose **Mix → Asymmetric**. Taper sets the exponent applied to each of the four oscillator levels and Noise before gain modulation. At 1.00 the levels move linearly. At 4.00 most of the gain is near the top. Double-click for the previous 3.00 setting. The Instrument input bypasses the taper. The graph shows the shared bus curve, which stays fixed as taper changes.

The knee readout estimates when a single bipolar unit-peak source reaches the first knee with no modulation. With the original limits the onset fraction is (0.36 / Drive) raised to the reciprocal of Taper. At unity Drive this gives 71.1% at 3.00 and 40.2% at 1.12. A sum of signals can saturate sooner. The clock position is approximate. The manual gives a qualitative description and no measured exponent.

Use the power_exponent from an independently checked taper fit as a candidate if it falls within 1.00–4.00. Round to two decimals and check the errors on intermediate and paired takes before using it. Pass the candidate to mixer_abx.py with --model Asymmetric --taper 1.12 and a held-out recording at a partial level. At full level all taper values give the same gain.

[Software results](../evidence/taper.txt) measure the 1.12 setting from 24 recordings at each of two sample rates. The largest error in predicting held-out two-input waveforms was 0.121% of the measured RMS. This tests agreement within the software model. Physical saturation limits and channel differences remain unknown.

## Fit a mixer preset

In Mix, choose Asymmetric. Open the Taper menu beneath the graph. Neg limit and Pos limit set the magnitudes of the two saturation limits in internal units, from 0.150 to 1.200. Knee sets the fraction of each limit where bending begins, from 0.250 to 0.950. Lower values start compression earlier. The graph follows the selected settings. Double-click each slider to restore its default. Earlier projects retain the 0.400 negative magnitude, 0.900 positive limit and 0.720 knee. These controls are software additions.

[Kiln](../build/Kiln-Beat.wav) plays the same two bars twice. Listen to the [isolated 808](../build/Kiln-Bass.wav) around the switch at 3.75 seconds. The second take uses 0.290, 0.610 and 0.580. Both use Taper 1.12 and unity Drive. The audio is loudness matched. The two presets retain their natural levels.

Use the 24 simultaneous recordings described below for Fit, Check, Between, Pair and Cross. Use an empty destination path. The profile tool creates a new preset based on an initialized instrument. Load it in a fresh instance because a preset also loads the sequence bank. Use the transfer tool below for copies of existing sounds.

```sh
python=build/qa/venv/bin/python
plugin=build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3
"$python" mixer_profile.py /path/to/taps "$plugin" build/my-profile --origin hardware
"$python" mixer_abx.py /path/to/Mixer-2-15.wav "$plugin" build/my-trial --origin hardware --tones 2 --level .8 --profile "build/my-profile/Mixer profile.json"
```

The first command divides both fitted limits by full-level gain and multiplies by 0.8 to express them in Bentriarch units. The fraction and exponent are dimensionless. This preserves the estimated onset relative to a unit-peak input. Absolute voltage and oscillator amplitude remain uncertain. The tool checks 19 held-out recordings using the rounded controls. It declines to export a preset if any relative RMS error exceeds 5% or a control falls outside its range. This threshold is a diagnostic choice. The second command checks a separate stereo line recording with three notes, applies only the four mixer settings, and produces a blind listening page. Use --origin software for software fixtures.

[Software tests](../evidence/mixer-profile.txt) exercise a deliberately changed curve at 48 and 96 kHz. The worst relative RMS prediction error was 0.074% or less across the held-out taps. This measures prediction from captured inputs. It does not measure similarity to a physical instrument. Repeat with bash qa-mixer-taps.sh followed by the path to the VST3.

## Apply a fit to existing sounds

[Download Fitted](../build/Bentriarch-Fitted.zip) for [20 alternate factory presets](FITTED.md). This example uses software recordings. The [checks](../evidence/fitted.txt) include four rendered sounds and separate sequence, tuning and comparison state tests.

Pass the same recording folder as above and a single Bentriarch preset or a folder of presets. Choose a new output folder. Include --stacks to require all 30 recordings. Use --origin software for software captures.

```sh
"$python" apply_mixer.py /path/to/taps "$plugin" "/path/to/Factory sounds" build/new-bank --origin hardware --stacks
```

The [tool](../apply_mixer.py) fits once and checks every copy before writing. It switches to Asymmetric, sets the four fitted controls, reloads each copy and reverses the edits in memory to verify the original preset byte for byte. Drive stays at the patch setting. External MIDI and audio files stay in place. Active mixer morphs with a second scene require disabling Morph mixer in a separate copy first. Older or host-specific files may need resaving with the current plug-in.

## Test three and four oscillators

[Three-oscillator blind test](../build/Mixer-3-ABX.html) · [Four-oscillator blind test](../build/Mixer-4-ABX.html) · [Software results](../evidence/mixer-stacks.txt)

These listening controls use two Bentriarch performances with different saturation limits and knee. Both use the same 1.12 taper and 80% active channel levels. The first uses the original limits and knee. The second uses the four controls recovered from a separate software calibration. An audible difference establishes only that these two settings can be distinguished.

For the hardware test, keep the original 24 tap recordings together and add the six takes in Mixer stacks.csv from the [recording kit](../build/Bentriarch-Reference.zip). Use Mixer-Taps.mid and 8 ft triangles at 220, 337, 271 and 407 Hz in that order. Choose a tuning span of at least 11 semitones. Record wave outputs 1 through 3 for Trio or 1 through 4 for Quartet, followed by Mixer Out as the last channel. All channels must share timing and gain calibration. Keep oscillator 4 down for Trio.

The profile command accepts the original set alone. Adding any stack recording requires all six. Use the explicit flag below to require them even if the directory is missing every stack recording. The five original training takes still determine the curve. The analyzer freezes those controls and scores all 25 remaining recordings. The stacks report compares one nonlinear stage after summing, separate nonlinear stages before summing and a linear sum. Each error is the RMS of the centered residual divided by the centered measured RMS. A shared-model error above 5% stops preset export.

For listening, use Mixer.mid separately. Record stereo line outputs of the same three or four pitches with each active level at 3 o'clock. Keep oscillator 4 within 2 Hz of 407 Hz. The analysis isolates 405–409 Hz to exclude a 403 Hz mixing product from the other oscillators. The two-oscillator listening test still uses a seven-semitone fifth.

```sh
python=build/qa/venv/bin/python
plugin=build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3
"$python" mixer_profile.py /path/to/taps "$plugin" build/stack-profile --origin hardware --stacks
for n in 3 4; do
  "$python" mixer_abx.py "/path/to/Mixer-$n-15.wav" "$plugin" "build/stack-trial-$n" --origin hardware --tones "$n" --level .8 --profile "build/stack-profile/Mixer profile.json"
done
```

The worst software error across all held-out recordings was 0.106% at 48 kHz and 0.037% at 96 kHz, rounded upward. The software already implements the shared nonlinear stage. Testing real oscillator and mixer recordings remains necessary to establish which model best predicts a physical instrument.

## Model and uncertainty

A [single owner's observation at the mixer jack](https://forum.moogmusic.com/t/matriarch-mixer-output-range-and-overdrive/22038) describes a sawtooth with substantially more clipping below zero. It also distinguishes single-channel clipping from the effect of raising several channels. This is useful evidence of direction. There is no complete measured transfer curve or calibrated recording available here.

At unit Drive the original asymmetric curve scales the tapered sum by 0.8. Its negative and positive limits are −0.40 and +0.90 in internal units. The curve remains linear up to 72% of each limit and joins a scaled tanh with continuous slope. These constants and the cubic taper are working estimates. The output tap preserves DC. The asymmetric main stereo path removes DC with a 7 Hz high pass. The switch crossfades between models. The two models have different gain, so check levels when changing modes.

[Bench results](../evidence/mixer.txt) use unity Drive and a 220 Hz sine at a replacement input, then add 331 Hz at equal level. These measurements use the mixer tap before filter, VCA and delay. The new curve creates a second harmonic and a 111 Hz difference product. Raw tap extrema and component levels are measured independently at 44.1, 48 and 96 kHz. The software sweep compares RMS against the linear response **after** the cubic taper. It cannot determine the physical knob law.

## Hardware measurement protocol

Use one 8-foot triangle oscillator playing A3, with all other mixer sources down. Record simultaneous oscillator wave output on the left and mixer output on the right. Use matched input gains and polarity, no normalization, no effects and no automatic gain. Keep gain constant across 9, 11, 1, 3 and 5 o'clock positions. Record separate stereo WAVs of at least two seconds each, with a steady center second. Retain photos, firmware, converter settings and original files. This tap comparison is separate from the main-output MIDI kit. Document AC coupling. An AC-coupled recording cannot establish absolute DC.

Run `.venv/bin/python mixer_capture.py --out build/capture.csv capture/*.wav`. The analyzer checks stability, polarity, alignment, headroom and consistent reference level. It estimates small-signal gain near the zero crossing and measures upper and lower extrema against the same reference amplitude, subtracting the fitted intercept. The loss column compares total AC RMS to the linear prediction from that gain. It records file hashes to keep results traceable. Validate the same settings with independent held-out captures before changing the default. Use separate two-tone captures to measure intermodulation. [Analyzer tests](../evidence/mixer-capture.txt) use synthetic fixtures only.

## Measure the final line output with one and two oscillators

Use the [reference MIDI kit](../build/Bentriarch-Reference.zip) and follow the Mixer instructions in its readme. Keep the three A3 notes aligned at 1, 4 and 7 seconds. Capture ten unnormalized stereo WAVs at one fixed gain and sample rate. Use the five clock positions 9, 11, 1, 3 and 5, written as 09, 11, 13, 15 and 17. Name the first series Mixer-1-09.wav through Mixer-1-17.wav. Repeat with the added fifth as Mixer-2-09.wav through Mixer-2-17.wav.

```sh
.venv/bin/python mixer_sweep.py /path/to/recordings build/line-output.csv
```

Each row covers one second starting 300 ms into a note. RMS uses both channels after DC removal. Relative level uses the median of the first setting in the same series. Spectral levels are Hann-windowed band powers within five FFT bins of the rounded target frequency, relative to the first oscillator's fundamental. The fifth puts several products near each other. For instance, twice the lower frequency minus the upper frequency is close to the difference frequency. The bands measure their combined energy. The filters and amplifier also affect the result. Use the simultaneous taps above to isolate the mixer.

The [software baseline](../evidence/mixer-sweep.csv) uses the extracted 0.29 VST3 with the asymmetric curve at unity drive, 18 kHz cutoff, zero resonance and zero detune. The two input gains use 20, 40, 60, 80 and 100 percent as reproducible software positions. Their correspondence to panel markings remains unmeasured. The single oscillator gained 39.53 dB from first to last. Two oscillators gained 37.44 dB relative to their own starting level. This is a software prediction awaiting physical recordings.

Run the following to repeat the software test. It includes known 48 and 96 kHz sine mixtures and checks for silence, overloading, displaced audio, short takes and incorrect oscillator count.

```sh
python3 reference_clips.py
build/qa/venv/bin/python test_mixer_sweep.py build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3
```

## Estimate the knob gains and saturation curve from paired taps

Use the simultaneous oscillator and mixer protocol above, with two separate sweeps. Record the first five takes as Fit-09.wav, Fit-11.wav, Fit-13.wav, Fit-15.wav and Fit-17.wav. Keep the second sweep independent and use Check-09.wav through Check-17.wav. Use one interface gain and sample rate. These files are different from the stereo line-output Mixer MIDI recordings.

```sh
.venv/bin/python fit_mixer.py /path/to/taps > build/transfer.json
.venv/bin/python test_fit_mixer.py
```

The [estimator](../fit_mixer.py) uses each central second, divides both channels by the direct oscillator peak estimate and fits the same asymmetric soft-clipping function used by the engine. It estimates a separate small-signal gain at each position, two saturation limits and one shared knee fraction. It removes constant offsets, so the reported limits are extrapolated relative to the fitted center. They are neither absolute voltages nor direct replacements for the engine's internal constants. Gain estimates depend on equal input sensitivities. The five points do not establish a continuous knob law.

A single reference peak (median of the five Fit takes) sets the units for all recordings. A small change in oscillator amplitude must move its position on the curve while the saturation limits stay fixed. Keep interface gains constant throughout. The analysis cannot distinguish every gain change from a change in the instrument. Check takes never participate in the fit. For each, the report gives RMS prediction error divided by recorded RMS after centering. It also records file hashes. The analyzer rejects duplicate file hashes, changes in reference level, implausible recordings, non-increasing gain and unresolved parameters. It cannot establish that two different files were genuinely separate performances. Inspect the raw captures, errors and fit conditioning before interpreting any parameters. Confirm the response with separate two-oscillator material before considering a model change.

The [synthetic checks](../evidence/fit-mixer.txt) exercise known gains, limits, a held-out gain mismatch, duplicate data and a linear path without identifiable knees. No hardware coefficients have been inferred or applied.

## Predict independent mixer recordings

Use Mixer-Taps.mid and the 24-row Mixer checklist.csv from the [reference kit](../build/Bentriarch-Reference.zip). Follow Mixer taps.txt. The two-tone test requires simultaneous oscillator 1, oscillator 2 and mixer output, in that order, in one three-channel WAV. Keep the same clock, sample rate and calibrated gain on all channels. This test uses a 337 Hz second triangle to vary relative phase. The separate main-output test above uses a fifth.

| Files | Channels | Purpose |
| --- | ---: | --- |
| Fit, 5 | 2 | Estimate the transfer and gain at each mark |
| Check, 5 | 2 | Check repeatability without updating the fit |
| Between, 4 | 2 | Test two competing gain curves between marks |
| Pair, 5 | 3 | Test both inputs at the same setting |
| Cross, 5 | 3 | Test opposing changes to the two input levels |

```sh
.venv/bin/python mixer_validation.py /path/to/taps --taper > build/mixer-validation.json
```

Omit `--taper` if the four Between takes are unavailable. The first channel stays at 220 Hz. Cross-09 uses 9 o'clock on channel 1 and 5 o'clock on channel 2. Cross-17 reverses these. Pair-13 and Cross-13 are separate recordings at the same settings.

The [analyzer](../mixer_validation.py) sums the two recorded oscillators after applying the independently estimated gains. It predicts the mixer waveform with the same shared saturation function used for the single oscillator. It reports the RMS of the centered residual relative to the observed AC RMS, the same error for a purely linear sum, level error and peak residual. There is no gain or time correction on the mixed result. Large errors can indicate unequal channel gains, additional saturation before summing, coupling or a recording problem. A clean fit alone does not show which circuit produced the sound.

The taper test treats 7 and 5 o'clock as the endpoints of the knob travel. It fits a power curve through the full-gain mark using the other four training positions in log space. It compares this with straight segments joining adjacent measured gains. Only the independent intermediate recordings score these curves. Document the real knob travel and check for mechanical differences before applying either model.

### Tell shared saturation from individual input saturation

Each Pair and Cross entry compares the sum through one curve (shared), each input through its own copy before summing (separate), and a linear sum. All three use the same gains from the single-input fit. Compare relative_rms first. The independent shape_relative_rms diagnostic projects a positive gain onto each prediction to isolate shape differences. It never changes the primary error. Negative correlations get unit shape error and no gain estimate. At low levels all three predictions can coincide.

The bands report includes energy near the difference and sum frequencies (117 and 557 Hz at nominal tuning) relative to the combined power of both fundamentals. A one-second Hann window uses bands within four Hz of the measured frequency bins and a reporting floor of −160 dB. Noise and other nonlinear stages can also contribute energy here. In the full-level software control, both products measure about −17.42 dB. Separate saturation and linear mixing both miss these products. These checks identify behavior in the software test and leave the hardware topology open.

### Software control

```sh
bash qa-mixer-taps.sh /path/to/extracted/Bentriarch.vst3
```

The [host](../MixerTapCheck.h) records 24 takes at each of 48 and 96 kHz from the VST3's actual oscillator and mixer buses. The software channel levels are 20% through 100% with 10% intermediate steps. The [alignment step](../prepare_mixer_taps.py) delays the oscillator references by 27.125 samples, derived from the 4× signal path. The first decimator contributes 15/4 frames, the odd-phase guard filter contributes (47−1)/2 frames, and averaging the four oscillator subframes contributes 1.5/4 frames of relative offset. This applies only to these software taps. No compensation is baked into the plugin.

The [results](../evidence/mixer-validation.txt) recover a power exponent within 0.001 of the implemented cubic law. The worst relative RMS error was 0.1173% for two inputs and 0.0492% at intermediate settings. This is a software control on a known transfer family. The test also checks that a deliberately changed mixer level affects prediction error without changing the fit. Full per-take measurements and hashes are in `build/mixer-taps/<rate>/validation.json`. No physical instrument contributed to these measurements.

## Listen for mixer coloration at one setting

For a held-out line recording, run the following after generating the MIDI kit. Choose an unused output directory. Use one or two oscillators as recorded and specify the candidate software channel level between zero (excluded) and one. Decide on that level before examining the held-out take. The example uses full gain as a hypothesis for the maximum hardware marking. The knob mapping remains unverified.

```sh
build/qa/venv/bin/python mixer_abx.py /path/to/Mixer-2-17.wav /path/to/Bentriarch.vst3 build/mixer-held-out --tones 2 --level 1 --model Asymmetric --origin hardware
```

Give the listener only listen.html. The [ABX protocol](ABX.md) applies. The analyzer checks the same steady one-second section in each note as the sweep, preserves stereo timing and applies 10 ms edge fades. For playback it resamples 96 kHz takes to 48 kHz and uses one gain per source across all three excerpts. Each pair must be within 0.2 LU and stay at or below −1 dBTP. Keep report.json and plugin.wav with the original file. The report includes the source declaration, file and binary hashes, settings and native measurements. The origin flag records your declaration. It cannot authenticate a recording. Tuning, oscillator shape, filter response and recording noise can also reveal the source.

[Software checks](../evidence/mixer-abx.txt) compare the two mixer curves at full gain on the same plugin. Run `build/qa/venv/bin/python test_mixer_abx.py /path/to/Bentriarch.vst3`. Coverage includes both sample rates, both oscillator counts, measured fundamentals, loudness checks and rejected malformed inputs. The sweep and listening scripts now share one renderer. The earlier host text setter mapped a 700-cent offset to 701 cents. The renderer now writes the normalized value and verifies the readback. It explicitly selects Mono, wide filter and unity drive. Use the 0.29 measurements as a new baseline.

## Using a control voltage at the mixer

Page 19 of the [Matriarch manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) describes summing CV with audio and gating external oscillator replacements. In 0.45, **Mix → DC mix** passes the steady part of utility signals through Mixer 1–4 and Noise. It starts off. Each of the six CV rows can feed one audio destination in addition to its CV output. The four oscillator channels follow their mixer gates. Noise stays independent of the oscillator gates.

**Shape an 808.** Load Asymmetric 808. In CV, use DC as Attenuator 1 input with control Off, set Amount to +25% and Audio Out to Noise. Set Noise to full. The cable replaces the generator. Toggle DC mix. The positive bias shifts the waveform along the saturation curve before it reaches the filters. Try a negative amount to drive the opposite side. Use the [bass solo](../build/Bias-Bass.wav) or [blind comparison](../build/Bias-Bass-ABX.html) to compare the two modes at matched loudness.

**Use the mixer as a pitch source.** Start with Initial saw in Mono, Asymmetric, Drive 1 and all four oscillator mixer levels at zero. Set Noise and Attenuator 1 as above. Enable DC mix. Set Attenuator 2 input to Mixer out, Amount to full and CV Out to Pitch 1. Route Osc 1 through Attenuator 3 to VCA 1 at 50%. With these settings a constant +0.25 produces +0.20 at the mixer. The pitch input maps that to one octave up. The same negative bias produces one octave down. The test uses a sine so the fundamental is easy to identify. These are internal units.

DC mix enables a 7 Hz blocker on the stereo listening path for both mixer curves. The filters, VCAs and delay still process the biased signal. Utility feeds directly to filter, VCA and delay inputs retain their own DC rejection. The raw mixer and filter taps can carry steady offsets. Keep raw auxiliary buses out of monitor feeds. Connecting a constant source can produce a transient. The [measurements](../evidence/mixer-dc.txt) separate startup, settled output and live switching. No physical mixer or converter measurements were used.

## Ember Study

[Players comparing paraphonic distortion](https://www.reddit.com/r/moog/comments/sghwzx) suggested varying input level, waveform and filter position. [Another discussion](https://www.reddit.com/r/moog/comments/1gcvj4p) places audible saturation earlier on the dial. These are listening impressions with different patches. The exercise uses software levels of 20%, 50% and 80% without assigning them to physical knob positions.

[24 measurements](../evidence/owner-mixer.csv) cover four waveforms, three levels and two cutoff settings. Each pass plays the same four-note progression with asymmetric HQ drive at 2× and resonance 0.52. The saw chord at approximately 1.2 kHz gained 30.18 LU in raw loudness between the lowest and highest levels. After matching to −20 LUFS, true peak fell from −8.16 to −13.74 dBTP. That measures peak reduction relative to loudness through the full patch. Mixer saturation and filter response remain intertwined.

Run `build/qa/venv/bin/python owner_mixer.py "$PLUGIN"` with Atlanta backing stems in build/atlanta. [Matched audio checks](../evidence/owner-mixer.txt) cover both PCM16 files and offline players. The beat uses the loudness-adjusted keys over the same backing. Live presets preserve their gain differences.

## Interstage saturation

In Flow, enable Stage sat to soften the signal between successive poles in each filter. The default is off. Both models saturate the feedback summing node. The additional stages use x / sqrt(1 + s x²) with a smoothed depth s from zero to one. The feedback solver uses the derivative of that same transfer. Existing filter state remains live during changes.

[72 runs](../evidence/ladder-response.csv) play a single A3 saw into the asymmetric mixer at 4× drive and measure the mixer and first low-pass output over the second half of one second. The final column measures gain at the 880 Hz cutoff relative to gain at 220 Hz. This is a harmonic comparison of a nonlinear system. At 48 kHz and 80% resonance, moving level from 20% to full changed this contrast from 8.77 to 7.40 dB in the original filter and 8.77 to 7.15 dB with Stage sat. The mixer samples matched across both models. Neither curve is calibrated to hardware.

[Switch tests](../evidence/stages.txt) compare the largest deviation from an unchanged path over the first 32 frames after switching against an abrupt switch. The smoothed deviation was below one fifth of the abrupt deviation in all nine route/rate combinations. [Matched listening](../evidence/stages-beat.txt) uses the same Dusk notes with only Stage sat changed. Run `build/qa/venv/bin/python drift_audition.py "$PLUGIN" --stages` after rendering the Atlanta stems.
