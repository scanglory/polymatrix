"""Compare two Bentriarch VST3 builds with matched, dry low-drive patches.

Run with the previous and candidate bundle paths, in separate host processes
so the two builds can share a plug-in ID. Outputs go to build/analogcheck.
"""
from pathlib import Path
import subprocess
import sys
import numpy as np
from pedalboard import load_plugin
from scipy.io import wavfile
from rack_compare import measure

out = Path('build/analogcheck')
out.mkdir(exist_ok=True, parents=True)


def render(bundle, wave, organic, drift, block, rate):
    p = load_plugin(str(Path(bundle).resolve()))
    p.voice_mode = 'Mono'
    p.voice_allocation = 'Stack all'
    p.wave = wave
    for i in range(1, 5):
        setattr(p, f'osc_{i}_level', .65 if i == 1 else 0.)
        setattr(p, f'osc_{i}_waveform', 'Global')
    p.delay = 0.
    p.rack_on = False
    p.detune = p.pitch_variance = 0.
    p.filter_amount = 0.
    p.cutoff = 2800.
    p.resonance = .15
    p.attack = 8.
    p.release = 160.
    p.amp_sustain = 1.
    p.parameters['drive'].raw_value = ((.52 - .1) / 7.9)**.5
    p.organic_drift = organic
    p.oscillator_drift = drift
    events = []
    for start, note, length in [(0, 57, 1.65), (1.75, 64, .4), (2.25, 60, .4), (2.75, 54, 1.)]:
        events += [(bytes([144, note, 104]), start), (bytes([128, note, 0]), start+length)]
    x = p(events, duration=4, sample_rate=rate, buffer_size=block).T.copy()
    assert np.isfinite(x).all() and .0001 < abs(x).max() < 1
    return x


def run(bundle, label):
    args = [('Triangle', True, 6), ('Saw', True, 6), ('Square', True, 6),
            ('Pulse', True, 6), ('Sine', True, 6), ('Triangle', True, 0),
            ('Triangle', False, 6)]
    for i, patch in enumerate(args):
        x = render(bundle, *patch, 512, 48000)
        np.save(out/f'{label}{i}', x)
    if label == 'new':
        for rate in (44100, 48000, 96000):
            x = render(bundle, *args[0], 127, rate)
            assert np.array_equal(x, render(bundle, *args[0], 512, rate))


if __name__ == '__main__':
    if sys.argv[1] == 'render':
        run(*sys.argv[2:])
    else:
        old, new = sys.argv[1:]
        for bundle, label in [(old, 'old'), (new, 'new')]:
            subprocess.run([sys.executable, __file__, 'render', bundle, label], check=True)
        audio = []
        for i in range(7):
            pair = [np.load(out/f'{label}{i}.npy').astype(float) for label in ('old', 'new')]
            assert np.array_equal(*pair) == (i >= 4), i
            if i in (0, 2):
                # A3, after the onset. Include neighbouring bins for pitch motion.
                for j, x in enumerate(pair):
                    spec = abs(np.fft.rfft(x[12000:60000, 0] * np.hanning(48000)))
                    assert abs(spec.argmax() - 220) <= 1
                    ratio = np.linalg.norm(spec[432:449]) / np.linalg.norm(spec[215:226])
                    if j == 0:
                        assert ratio < .001
                    else:
                        assert .005 < ratio < .08
            if i < 4:
                print(i, 'relative difference dB', 20*np.log10(np.std(pair[1]-pair[0])/np.std(pair[0])))
            if i in (0, 2):
                for x in pair:
                    x[-1200:] *= np.linspace(1, 0, 1200)[:, None]
                    x *= 10**((-20-measure(x)[0])/20)
                    level, peak = measure(x)
                    assert abs(level+20) < .1 and peak < -1
                    audio.append(x)
        wavfile.write(out/'Clean-AB.wav', 48000, np.rint(32767*np.vstack(audio)).astype('int16'))
        print('Low-drive comparison and bypass checks PASS')
