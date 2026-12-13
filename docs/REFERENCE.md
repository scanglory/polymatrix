# Sound Lab reference ledger · 2026-12-12

**Hardware fidelity unverified.** The [Filter Bloom session](#filter-bloom-public-session) supports exploratory listening. No controlled direct-output recording passed calibration intake. Keep the development comparisons separate from hardware comparisons. No source code from the five filter candidates below was integrated.

## Source material

Local research copies live outside Git in `~/Library/Caches/PolyMatrix/references/`. They may be evicted. Retrieve the original files from these links and check SHA-256 before repeating this review.

- [Matriarch manual, January 2023](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf#page=10), signal flow on printed p. 10, SHA-256 `66f64a5de7cdd5d6114e46d09000f2fe8546dc12dee31126cd2de7fa880ad188`.
- [Patching with Intention, vol. 1](https://cdn.inmusicbrands.com/Moog/Matriarch/Patchbook_Matriarch_Patching_With_Intention.pdf), SHA-256 `2886b13aec69e2617283b5b2dcba6548e729a567c83dfa3998cdcbc18fec7d67`. Pages 2–4 give a useful future stereo test. Compare inverted modulation with aftertouch and velocity variants. No diagrams or artwork are included in the project.

### Audio intake

[Track Pieces, author’s description and permission](https://www.elektronauts.com/t/free-sample-pack-ten-samples-ready-to-use-or-mangle-further/256359) by sonicmutesonic, September 24, 2026. The author permits royalty-free use, including in commercial music, and prohibits resale or redistribution of the samples. Keep [the archive](https://files.sonicmutesonic.com/A001_Track-Pieces_FREE.zip) and extracted files private and out of builds. Cached as A001.zip, SHA-256 `4df0362816d503aff5d0d5ccfe10bcff87f1de09eb299ad3ec893631dfe4ab3d`.

The producer reports processing a mix of Matriarch, Vermona Perfourmer and acoustic sources. Per-file attribution, patch controls, output tap, gain, converter and processing are unknown. Key and tempo hints in filenames are unverified. **Qualitative context only.** [File inventory](secondary.csv) from macOS afinfo and shasum shows seven 48 kHz files and three 96 kHz files, all 24-bit PCM, despite the post listing only 48 kHz. No blind judgments have been made.

[Monosounds Vol. 2](https://monosounds.studio/product/moog-matriarch-samples/) advertises direct recording and a paid royalty-free pack. No purchase or license acquired. Patch state and capture calibration could not be verified. [Quick Patch](https://www.youtube.com/watch?v=pzOytr7fxew) is a compressed demonstration with some settings, for streaming context only. No reuse rights established.

[Robemusic’s filter study](https://robemusic.com/matriarchfilterdeepdivepart2/) gives listening landmarks for the four waveforms starting at 07:58 and series filtering at 27:55. Use it to check routing by ear. [CUCKOO’s Matriarchives](https://www.patreon.com/cuckoomusic/shop/matriarchives-sample-pack-101586) offers multisampled patches for listening across registers. Neither source entered the numerical comparisons. No paid library was acquired.

## Hardware control map and measurement plan

These are targets from the manual, independent of current software coverage. Clock positions are landmarks, not transfer functions.

| Manual section | Controls and signal path | Test or uncertainty |
|---|---|---|
| Oscillators, pp. 13–16 | Four independent octave switches (16′, 8′, 4′, 2′). Rear global tuning. Frequency knobs 2–4 default to ±7 semitones, configurable. Triangle, saw, square and narrow pulse. | Isolate each wave output and main output. Estimate pitch drift, pulse duty, DC and harmonic rolloff. Sine is a diagnostic signal only. |
| Oscillator sync and jacks | Enable globally, then reset 2 from 1, 3 from 2, 4 from 3 as selected. Pitch, pulse width and linear FM inputs. | Record unsynced phase across new gates before assuming reset. Sweep follower tuning with one sync pair active. |
| Mixer, pp. 17–19 | CP3-style sum with four oscillator levels, white noise and external signal. Channel inputs can replace normal sources. Manual describes audible saturation above roughly 11 o’clock. | Sweep each level alone and then two tones together. Preserve original gain for compression and intermodulation tests. Noise color depends on global settings. |
| Filters, pp. 20–24 | Shared cutoff (panel 20 Hz–20 kHz). Bipolar spacing offsets only filter 1, positive raises it. Independent resonance controls approach oscillation around 3 o’clock. Bipolar envelope amount and zero to full 1 V/oct keyboard tracking. | Measure both outputs with fixed input, tracking off, envelope centered. Sweep spacing both directions. Measure resonance onset and bass loss separately. |
| Filter mode | Series sends HP1 through LP2 to both VCAs. Parallel sums HP1 and LP2 to both. Stereo sends LP1 to VCA1 and LP2 to VCA2. | Check phase cancellation and path gain with matched cutoffs. A subtractive HP approximation needs separate validation. |
| Envelopes and output, pp. 25–31 | Filter and amp each set attack, decay, sustain level and release. Time controls span about 2 ms–10 s. Amp mode drives both VCAs from amp ADSR. Split uses filter ADSR on 1 and amp ADSR on 2. Drone holds open. | Capture short and held gates, release during attack and retrigger during decay. Fit stage contours and VCA law independently. Keep main volume fixed. |
| Stereo delay, pp. 32–35 | Time covers 35–780 ms. Spacing offsets delay 1 relative to 2. Sync selects clock divisions. Feedback recirculates, ping pong cross-feeds and mix blends dry/wet. | Use isolated transients, measure tap times, channel order, decay and spectra by repeat. Modulate time slowly. BBD clock, bandwidth, companding, noise, nonlinear feedback and modulation behavior remain unvalidated. |
| Modulation and utilities, pp. 36–43 | Main rate 0.07–1300 Hz. Sine, saw, ramp, square, stepped triangle and smooth random. Wheel controls depth. Pitch amount targets all, odd or even oscillators. Separate PWM and cutoff depth. Auxiliary LFO 0.07–520 Hz, bipolar attenuators and mults. | Test static wheel positions, then record one destination at a time. Log clock and patch cables for stepped modulation. |
| Paraphony, p. 50 | One key controls all four in mono. Duo assigns 1+2 then 3+4. Four-note mode assigns one oscillator per key starting at 1 after all keys lift. Multi Trigger switches between legato and each-key envelope retrigger. | Replay overlapping notes in both orders, release inner notes and add a fifth. Check allocation and shared envelope separately. |

Component tolerances, bias and thermal behavior, saturation asymmetry, feedback compensation, exact knob tapers, filter pole interactions and unit-to-unit variation remain unknown. The manual documents musical behavior and does not establish circuit equivalence.

## Controlled recording protocol

1. Record owner consent and allowed analysis/distribution, device and firmware, warm-up, tuning, global settings, panel photo and cable list. Save exact timestamped MIDI, including bend and wheel. Use dry main L/R line outputs into a documented interface with fixed gain, effects and automatic gain off. Capture silence and a calibration tone. Note alternate taps separately.
2. Record native 24-bit WAV, preferably 96 kHz, with at least 12 dB of peak headroom. Record three passes. Keep originals and hashes. Document any resampling and align onset without eliminating relative stereo delays.
3. Begin with one oscillator at 8′, A3, each waveform, mixer at 9 o’clock, stereo filters open, both resonances minimum, spacing and envelope amount centered, tracking off, amp sustain maximum, delay dry, modulation zero. Add a detuned second oscillator, sweep mixer, then test filters, gates, chords and delay independently. Match the actual software event schedule for each pair.
4. Retain unscaled audio for gain tests. Apply one constant stereo gain per audition clip using the same active RMS window, check clipping and record gain. Compare harmonic levels, cutoff and resonance, 10–90% attack, decay toward sustain, stereo correlation, repeat spectra and out-of-band folding. Randomize A/B identities and ABX trials, log seed, listener, monitoring chain, trial answers and timbral notes before revealing labels. Report uncertainty. Do not convert preference into percent fidelity.

## Source and redistribution review

Repository snapshots checked via GitHub HEAD, file trees and upstream license or module declarations. This is a source review only. No third-party candidate has passed a local ARM64 compatibility test.

| Reviewed source | Decision |
|---|---|
| [MoogLadders a968ec6](https://github.com/ddiakopoulos/MoogLadders/tree/a968ec6ddfe1cf9b228faea277cb0e66a060639a#models--licenses) | C++ comparative reference. Licensing varies by implementation despite root Unlicense. Investigate Improved (ISC) and RKSimulation (BSD) individually with notices. Exclude Simplified (custom) and Huovilainen (LGPLv3) from direct incorporation. |
| [dshr/MoogFilter e8c2075](https://github.com/dshr/MoogFilter/blob/e8c2075646f12b314144e3487dadec430d43a3c2/Source/MoogFilter.cpp) | MIT repository. Keep copyright and permission notice if used. Legacy JUCE project, 12 kHz clamp, two in-place iterations reusing overwritten input. Recheck coefficient initialization and resampling before considering a port. |
| [chowdsp_utils e97b826](https://github.com/Chowdhury-DSP/chowdsp_utils/tree/e97b826ef3de0b0fd92b15cb2e286076f678d8b9) | Modular C++ toolkit. README lists chowdsp_filters and chowdsp_dsp_utils as GPLv3. Exclude those modules from a proprietary build absent separate permission. Review dependencies per module. |
| [Surge XT cd2962f](https://github.com/surge-synthesizer/surge/tree/cd2962fefa93194be81684a3a281aeef0b29a390) | GPLv3 application, useful external comparator. No copied code. Its libs/sst/sst-filters submodule requires independent review before reuse. |
| [DaisySP 2c72eaf](https://github.com/daisyaudio/DaisySP/blob/2c72eaf9eac5fc0dca1919d65d606da907832618/Source/Filters/ladder.h) | Promising standalone C++ benchmark. Teensy-derived ladder has explicit permissive terms including copyright, funding and permission notices. Internal 4× linear oversampling affects comparison cost. Avoid doubling it unintentionally. |
| [JUCE 70ab2db](https://github.com/juce-framework/JUCE/blob/70ab2dbca5af5768dea1c1c2de71cff9f74e7c85/LICENSE.md) | Framework in local checkout at review. AGPLv3 or JUCE commercial terms. Verify the applicable JUCE license and distribution obligations before releasing any build. |

## PM0.4 · Secondary shape comparison

[Quixotic7’s April 2022 post](https://forums.synthstrom.com/discussion/4568/moog-matriarch-wavetables) links the [owner-shared collection](https://drive.google.com/file/d/1hvZgDHdfJLzfRtHDieHtpR37AQs8kCOy/view?usp=sharing). The author reports sampling their Matriarch into Ableton, trimming at zero crossings and processing in Serum. No explicit redistribution license was established. Keep the archive private. No sampled audio, derived audio tables or playback assets from this collection are included. The local archive name is quixotic7.zip in the cache above, with its SHA-256 pinned in shape_check.py.

The Sing-Saw, Sing-Square, Sing-Pulse and Sing-Tri files are mono float32, tagged 44.1 kHz. Each contains 256 frames of 2048 samples. These are processed cycles, with unknown input pitch, signal tap, gain, polarity, filtering and resampling. The frame distribution does not represent 256 independent hardware trials. Do not infer real-time drift, timing, absolute pitch or circuit values.

Run the standard tests, then run `.venv/bin/python shape_check.py` with the cached archive. [Harmonic profiles](../evidence/shapes.csv) compare each cycle’s harmonics relative to its fundamental against the engine’s stereo left channel at 96 kHz, 220 Hz, 250–750 ms after onset. [Shape summary](../evidence/shape-check.txt). Mean absolute dB difference across H2–H8 relative to the median profile was 0.18 dB for saw. The pulse table spent about 84.5% above its own mean. Testing the complementary duty of 15.5% reduced the pulse difference from 19.77 to 0.80 dB. The original quarter-cycle pulse has deep fourth and eighth harmonic nulls, which dominate this metric. This is an in-sample descriptive fit only. The square and triangle tables contain even harmonics missing from the symmetric software models. The origin of that asymmetry is unknown.

The PM0.4 high-note stress test (commit 3c69f5e) uses the PM0.3 A7 setup with drive 7. The second column of each pair doubles the whole engine rate then decimates, also changing the oscillator taper relative to pitch. Neither configuration passed the −43 dBc gate across all rates. Keep 25% as the live default. The extra narrow WAVs are original mathematical pulse renders for comparison only.

## Filter Bloom public session

[semi-oddular's Filter Bloom demonstration](https://www.youtube.com/watch?v=zSZen_rYzjw) links a [shared recording folder](https://drive.google.com/drive/folders/1RJ7kNWywWP33qhuZwpGpPtDH91q5PJ33?usp=sharing). The WAV subfolder has 19 individual notes covering C1 through C7 in major thirds and a [continuous take](https://drive.google.com/file/d/1zbWsoBzS5yQAfSQ_xUbM1toqjw-kRt7P/view). The recording is attributed to a Matriarch by the creator. The all-notes file is stereo 44.1 kHz float32, 110.5 seconds. The WAV reader skips an unrecognized non-audio chunk. The file hash, dimensions, peak and spectral checks apply to the decoded audio and original file as appropriate. Keep the source audio and the local player containing excerpts out of releases.

This is a **partially controlled patch reference**. The repeated note pattern and audible filter motion support patch matching across registers. It is missing synchronized input MIDI, verified patch settings, calibrated gain, known processing and isolated module outputs. Peaks occur near the note labels and at other octaves. Inferring individual oscillator waveforms, filter transfer curves, mixer drive or drift from this recording would be unreliable.

To reproduce with Bentriarch 0.71, save the original all-notes file as `build/bloom/session.wav` and run the following from the project root.

```sh
build/qa/venv/bin/python bloom_reference.py build/bloom/session.wav "$plugin"
```

The script verifies the original SHA-256, checks 19 sustained regions at three thresholds, then checks a spectral peak near every expected pitch. It resamples to 48 kHz and compares the first four seconds of each note with a single estimated mono-mode patch played at velocity 100. For each stereo window it sums the left and right Hann FFT powers before computing the power-weighted mean frequency. [Note measurements](../evidence/bloom-notes.csv) report the opening quarter second, the brightest quarter second and the mean over seconds three to four. A higher centroid usually means a brighter sound. These are descriptive measures from the same notes used for tuning.

[Local blind test](../build/bloom/Bloom-ABX.html) uses C3, C4 and C5. Both sides have a 10 ms fade in and 50 ms fade out and one fixed loudness adjustment per stereo clip. The [replay checks](../evidence/bloom.txt) cover preset recovery, buffer sizes 127 and 512, and loudness after quantization. The player tests whether a listener can tell the clips apart. Any cue could reflect the patch, input timing or recording chain. No hardware similarity score follows from this test.

## Sustained level movement

Bentriarch 0.73 replayed 19 note starts from Filter Bloom in a single 110.5 s timeline for each mode at 44.1 kHz. Each note lasts 4.5 s at velocity 100. Both modes use the same estimated patch and four cents of drift. Preset reloads at 127 and 512 frames gave identical samples per mode. With Drift at zero the two modes matched over the opening four seconds.

For each note, take the standard deviation of 40 stereo RMS levels in dB over seconds 2–4 (50 ms windows). The [median absolute gap](../evidence/bloom-drift.csv) from the recording was 0.6594 dB for repeating drift and 0.4705 dB for Organic. Organic came closer on 10 of 19 notes. These are whole-patch fluctuations. Filter decay, oscillator phase, tuning and recording effects can all change this result. The single seed and patch limit generalization.

[Repeating against recording](../build/bloom/Repeating-ABX.html) · [Organic against recording](../build/bloom/Organic-ABX.html). Each local test uses C3, C4 and C5. Keep the listening pages and recording out of distribution.

Run after the Bloom analysis and Apple Silicon package build. Set PLUGIN to the VST3 bundle path.

```sh
build/qa/venv/bin/python bloom_drift.py build/bloom/session.wav "$PLUGIN"
build/qa/venv/bin/python drift_audition.py "$PLUGIN"
```
