# Matriarch listening references

## Oscillator shapes

[Quixotic7's Synthstrom post](https://forums.synthstrom.com/discussion/4568/moog-matriarch-wavetables) documents sampling into Ableton, trimming at zero crossings and processing through Serum. Only the four Sing-* files enter this comparison. Each has 256 frames of 2,048 samples. Frames can be related by editing or interpolation. The basic-shape file has just four distinct frames. No recorded waveform is embedded in Bentriarch.

The [engine probe](../oscillator_probe.cpp) measures one second of the first oscillator tap at A3, 48 kHz, 4× source rate, full sustain and zero detune. For each frame and probe, divide harmonic magnitudes by the fundamental. Compare the 31 amplitudes at H2 through H32 with the per-harmonic median of the table. The residual below is the square root of the sum of squared amplitude differences, expressed as a percentage of the fundamental. Phase, absolute gain, pitch drift, onset, aliasing and perception are outside that metric.

| Wave | Current residual | Width experiment |
|---|---:|---:|
| Saw | 2.426% | — |
| Triangle | 2.974% | — |
| Square | 5.717% | 0.167% |
| Narrow pulse | 6.692% | 0.395% |

The square experiment uses 50.46% high time. The pulse experiment uses 15.234375% instead of 15.5%. The shorter side is measured at the midpoint between each frame's extrema. Polarity does not affect magnitudes. These are fits to the same tables used for evaluation. They have no independent validation across units, pitches, modulation settings or recording chains. A nonzero square second harmonic could also reflect signal-path asymmetry. The release retains its existing defaults.

[Measurements](../evidence/oscillator-probe.txt) · [Harmonic detail](../evidence/oscillator-harmonics.csv) · [Level checks](../evidence/width.txt)

[Listen](../build/Width.wav) or [test blind](../build/Width-ABX.html). Both versions use the native software engine. The square starts at 0 s, narrow pulse at 3.75 s, experimental square at 7.5 s, experimental pulse at 11.25 s. A listener result measures discrimination between software versions. Neither is a hardware take.

## Optional width profile in 0.22

The engine now exposes the test widths through Mix > Offset square & pulse. The bias slews during changes. The [sweep](../evidence/width-sweep.csv) compares both shapes at seven pitches from 55 to 3520 Hz and three rates, 44.1, 48 and 96 kHz. Each comparison uses at most 32 harmonics below 44% of sample rate. It uses the same table at every pitch. The oscillator tap averages oversamples, so the upper partials include that roll-off. Spur columns show the strongest bin outside a two-bin radius of integer harmonics on that tap, relative to the fundamental. They include leakage and do not measure aliasing at the filtered main output.

All 42 magnitude residuals decreased with the offset. The difference was smaller high up. For a 3520 Hz pulse at 44.1 kHz, the residual went from 13.84% to 11.78% with only five harmonics in range. Pitch-specific physical recordings are still needed. The sweep only needs the measured CSV already in the project.

```sh
clang++ -std=c++20 -O3 width_sweep.cpp -o build/sweep
build/sweep >build/sweep.f32
.venv/bin/python width_sweep.py
```

## Additional leads

- [MonoSounds Vol. 2](https://monosounds.studio/product/moog-matriarch-samples/) offers useful finished-patch references. [Preview measurements](../evidence/preview.csv) cover the 17 public MP3s downmixed to mono at 24 kHz. Peak timing uses 10 ms RMS bins from the first bin within 40 dB of maximum. Active span extends to the last such bin. Power below 150 Hz and above 2 kHz uses the full clip after DC removal. These metrics depend on pitch and processing and cannot calibrate mixer drive.
- [Viper Synth](https://lfoaudio.com/products/viper-synth) describes 133 sampled instruments. It provides context for preset variety. No library was purchased or tested.
- [Tuesday Samples](https://tuesdaysamples.com/blogs/news/moog-matriarch-synth-presets) discusses how to document patch setups. Steps.mid and Steps.txt in the release reproduce the input notes and ordered changes from a fresh instance.
- [PresetPatch](https://www.presetpatch.com/synth/moog-matriarch) lists patch sheets and JSON. The download links inspected lead to sign-up. No files were imported. [Moogy Mushroom Madness](https://www.presetpatch.com/f/moog-matriarch/moogy_mushroom_madness_json) links to a [public performance](https://www.youtube.com/watch?v=6kQ1q5dSqEQ). The patch settings and recording chain were not verified.

## Reproduce

Place the original Synthstrom ZIP at build/wavetable/reference.zip. The analyzer checks the archive hash. Only the preview script uses the network.

```sh
clang++ -std=c++20 -O3 oscillator_probe.cpp -o build/oscillator_probe
build/oscillator_probe >build/wavetable/probe.f32
.venv/bin/python wavetable_probe.py
clang++ -std=c++20 -O3 width_demo.cpp -o build/width
build/width >build/width.f32
.venv/bin/python width_compare.py
.venv/bin/python blind_test.py build/Width-Stock.wav build/Width-Experiment.wav build/Width-ABX.html
.venv/bin/python preview_profile.py >build/preview.csv
```
