# What to measure against a Matriarch

**Start with the level leaving the mixer and the way each filter reacts to it.** These stages affect dry bass, leads and chords. A wrong level at the mixer can make a good filter sound wrong. The ranking below is an engineering judgment. No controlled Matriarch recordings or listener results were available.

## A difference worth auditioning now

At revision `628477c`, [Plugin.cpp](../Plugin.cpp) selects [Filter.h](../Filter.h) model 1 at 4×. It saturates the feedback summing node. Model 2 also compresses between stages. Both pass the [small-signal and stress checks](../filter_test.cpp). They diverge under drive.

| Resonance | Model 1 gain | Model 2 gain | Model 1 third harmonic | Model 2 third harmonic |
|---|---|---|---|---|
| 0 | −2.48 dB | −5.11 dB | −29.95 dBc | −20.89 dBc |
| 0.8 | −11.82 dB | −11.94 dB | −49.65 dBc | −35.27 dBc |

Each run started with a fresh filter at 48 kHz. Feed `Filter::tick` a 220 Hz sine of peak 0.8 with a 1 kHz low-pass pole setting, 4× processing and Wide and Boost off. Discard the first half second. Over the next second, divide the 220 Hz Fourier amplitude by input peak for gain and the 660 Hz amplitude by the 220 Hz amplitude for the third harmonic. Convert both ratios with 20 log₁₀. The same test at 44.1 and 96 kHz gave differences under 0.01 dB from the 48 kHz results.

Try the resonant case first. The third harmonic moves about 14 dB with little fundamental change. Compare a bass sweep at matched playback loudness too. This isolates a software difference. Only a reference capture can tell which curve is closer.

## Experiments in priority order

1. **Calibrate the mixer first.** [Moog’s manual, pp. 17–20](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf#page=17) describes a CP3-derived mixer with gentle distortion above roughly 11 o’clock. [MixerModel.h](../MixerModel.h) assumes a static curve. Use the [24-take protocol](MIXER.md#predict-independent-mixer-recordings) to fit five single-input levels, then score independent intermediate and paired levels. Inspect compression, waveform error and the 117 and 557 Hz products of the 220 and 337 Hz pair. Repeat at lower and higher pitches before adding frequency-dependent coloration. Keep HQ drive fixed. Its [aliasing measurements](MIXER.md#hq-drive) answer a separate question.

2. **Isolate the ladders.** [Moog, pp. 20–24](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf#page=20) identifies 904A ancestry and separate filter inputs and outputs. Bypass the mixer with a measured sine sweep at three input levels. Log both channels’ gain, phase, resonance peak, bass loss, harmonics and oscillation onset. Fit the quiet sweep first. The software pole setting gives [about −12 dB](../evidence/highpass.csv) at zero resonance. Compare driven sweeps and reserve a different cutoff and a two-tone input for evaluation. Check high-pass and parallel cancellation separately. If both models miss the level dependence, benchmark a nonlinear ladder using [D’Angelo and Välimäki’s study and corrections](https://research.spa.aalto.fi/publications/papers/icassp13-moog/). Their benchmark uses circuit simulation.

3. **Separate oscillator shape from motion.** Record all four Wave Outs together for a minute at several octaves with sync, modulation and Pitch Variance off. Measure cents over time, shared versus independent motion, beat periods, pulse width and harmonic phase relative to the fundamental. [Engine.h](../Engine.h) uses four fixed sine rates for drift. Compare them with seeded, slowly varying common and individual offsets fitted to those traces. Preserve phase across gates. For saw shape, test [Pekonen et al.’s pitch-dependent equalization approach](https://link.springer.com/article/10.1155/2011/785103) on held-out pitches. The [edited wavetable comparison](SAMPLED-REFERENCES.md) cannot establish physical drift or phase.

4. **Measure attack and release separately from amplifier gain.** [Moog, pp. 25–31](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf#page=25) provides envelope outputs and 902-derived VCAs. Capture envelope voltage with a suitable DC-coupled input alongside a steady tone through the VCA. Compare short gates, interrupted releases and retriggers with the engine’s fixed exponential contours and gain multiplication. Track 10–90% rise, release to −40 dB and gain versus envelope voltage.

5. **For wet patches, measure successive echoes.** Extend the [375 ms single-echo test](../delay_reference.py) with short and long times, quiet and loud bursts, then feedback. Track level and treble loss per repeat and recovery after loud attacks. [BucketDelay.h](../BucketDelay.h) assumes 4,096 slots and fixed detector times. [Holters and Parker](https://www.hsu-hh.de/ant/wp-content/uploads/sites/699/2018/09/Holters-Parker-2018-A-Combined-Model-for-a-Bucket-Brigade-Device-and-its-Input-and-Output-Filters.pdf) model the clock and surrounding filters together. Their Juno-60 measurements supply a method only.

## Listening decision

Follow the [capture protocol](REFERENCE.md#controlled-recording-protocol). Warm up for at least 15 minutes, log settings, calibrate channel gains and preserve unscaled recordings. Reserve independent performances before fitting. Use the [three-pass test](TESTING.md#repeat-listening-test) for dry A3 repeatability. It compares stock and pitch-adjusted renders. New DSP candidates require separate renders.

For each candidate, play the held-out hardware reference and two randomly ordered software versions of the same MIDI phrase. Ask which sounds closer. Match within 0.2 LU with one gain per stereo take and at least 1 dB of true-peak headroom. Keep preference separate. Use [ABX](ABX.md) to test discrimination, including hardware against hardware. Commit to excerpts and trial counts before listening, retain every result and repeat on fresh phrases. Keep changes optional until they improve held-out measurements and blind similarity judgments without breaking recall, stability or the real-time CPU budget.
