"""Exercise all six attenuated audio sources and eleven inputs in the VST3."""
from pathlib import Path
import sys

import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())
rows = [f"{kind}_{i}" for kind in ("attenuator", "route") for i in range(1, 4)]
events = [(bytes([144, 57, 100]), 0.)]


def setup(dest):
    p = load_plugin(bundle)
    p.voice_mode = "Mono"
    p.wave = "Sine"
    p.detune = p.resonance = p.spacing = 0.
    p.amp_sustain = 1.
    p.cutoff = 9000.
    for i in range(1, 5):
        setattr(p, f"osc_{i}_level", .75 if dest == f"Mixer {i}" else 0.)
    if dest == "Noise":
        p.noise = .75
    if dest.startswith("Delay"):
        p.feedback_path = "Stereo"
        p.feedback = 0.
        p.delay = 1.
        p.delay_time = 75.
        p.delay_spacing = 0.
    return p


def patch(p, row, dest, amount=.6, source="Osc 1"):
    setattr(p, row+"_input", source)
    setattr(p, row+"_amount", amount)
    setattr(p, row+"_audio_out", dest)


def play(p, block=127, rate=48000):
    y = p(events, duration=.5, sample_rate=rate, buffer_size=block)
    assert np.isfinite(y).all() and abs(y).max() < 1
    return y[:, -rate//4:]


destinations = [f"Mixer {i}" for i in range(1, 5)] + ["Noise"] + [
    f"{stage} {side}" for stage in ("VCF", "VCA", "Delay") for side in (1, 2)]
for i, dest in enumerate(destinations):
    p = setup(dest)
    row = rows[i % 6]
    patch(p, row, dest)
    q = load_plugin(bundle)
    q.raw_state = p.raw_state
    assert getattr(q, row+"_audio_out") == dest
    y = play(p)
    assert np.array_equal(y, play(q, 512)), dest
    rms = np.std(y, axis=1)
    if i < 5:
        assert min(rms) > .001, (dest, rms)
    else:
        ch = int(dest[-1])-1
        assert rms[ch] > .001 and rms[1-ch] < 1.e-7, (dest, rms)
    channel = y[np.argmax(rms)]
    assert np.argmax(abs(np.fft.rfft(channel)))*4 == 220, dest
    patch(q, row, dest, 0.)
    assert abs(play(q)).max() < 1.e-6, dest
    print(dest, row, "L/R RMS", rms.round(6), "zero, isolation and recall PASS", flush=True)

for sr in (44100, 48000, 96000):
    def vca(first, second, tap=False, cv=False):
        p = setup("VCA 1")
        patch(p, rows[0], "VCA 2" if tap else "Off", first)
        patch(p, rows[1], "VCA 1", second)
        if cv:
            p.attenuator_1_destination = "Cutoff 1"
        return play(p, rate=sr)

    normal = vca(.6, 0.)
    inverted = vca(-.6, 0.)
    split = vca(.6, 0., tap=True)
    assert abs(normal[0]).max() > .01 and np.max(abs(normal + inverted)) < 1.e-6
    assert np.array_equal(normal[0], split[1]) and abs(split[0]).max() < 1.e-7
    assert abs(vca(.6, -.6)).max() < 1.e-6
    assert abs(vca(.6, 0., cv=True)).max() < 1.e-6
    p = setup("VCA 1")
    patch(p, rows[0], "VCA 1", .6)
    patch(p, rows[-1], "VCA 1", -.6)
    assert abs(play(p, rate=sr)).max() < 1.e-6
    p = setup("VCA 1")
    patch(p, rows[0], "VCA 1", 0.)
    p.attenuator_1_control = "Osc 2"
    p.osc_2_range = "4 ft"
    ring = play(p, rate=sr)[0]
    spectrum = abs(np.fft.rfft(ring*np.hanning(len(ring))))
    assert min(spectrum[55], spectrum[165]) > 100*spectrum[110]
    print(sr, "Hz polarity, cascade, tap break, summing null and 220/660 Hz sidebands PASS", flush=True)
