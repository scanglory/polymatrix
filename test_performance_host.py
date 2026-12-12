"""Measure released key tails, latch replacement and pedal-up via the VST3."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())


def play(rate, events, **params):
    p = load_plugin(bundle)
    p.wave, p.detune, p.amp_sustain, p.release = "Triangle", 0., 1., 10.
    for name, value in params.items():
        setattr(p, name, value)
    audio = p([(bytes(msg), t) for t, *msg in events], duration=1.1,
              sample_rate=rate, buffer_size=127)[0]
    assert np.isfinite(audio).all()
    return audio.astype(float)


def rms(x):
    return np.mean(x*x)**.5


for sr in [44100, 48000, 96000]:
    times = []
    for ms in [0, 5, 50, 125]:
        y = play(sr, [(.1,144,48,100), (.2,144,60,100),
                      (.45,128,60,0), (.85,128,48,0)],
                 voice_mode="Four notes", voice_allocation="Reset",
                 osc_1_level=0., osc_2_level=.5, osc_3_level=0.,
                 osc_4_level=0., mixer_gate_hold=float(ms))
        ref = rms(y[int(.35*sr):int(.44*sr)])
        assert ref > .001 and rms(y[int(.68*sr):int(.82*sr)]) < ref*.05
        start = int(.45*sr)
        width = int(.008*sr)
        sums = np.cumsum(y[start-width:]**2)
        times.append(np.flatnonzero((sums[width:]-sums[:-width])/width < (.5*ref)**2)[0]*1000/sr)
    offsets = np.array(times)-times[0]
    print(sr, "Hz added mixer gate duration (ms)", offsets.round(2))
    assert max(abs(offsets-[0,5,50,125])) < 2

    events = [(.1,144,48,100), (.2,128,48,0)]
    pedal = play(sr,
                 [events[0],(.15,176,64,127),events[1],(.55,176,64,0)],
                 arpeggiator=True, tapped_tempo=120.)
    assert rms(pedal[int(sr*.3):int(sr*.54)]) > .001 and rms(pedal[int(.85*sr):]) < .0001
    latch = play(sr, events+[(.55,144,60,100),(.65,128,60,0)],hold_keys=True)
    for t, expected in [(.27,131),(.75,262)]:
        x = latch[int(sr*t):int(sr*(t+.24))]
        hz = np.argmax(abs(np.fft.rfft(x*np.hanning(len(x)),n=sr)))
        assert rms(x) > .001 and abs(hz-expected)<4, hz
    print(sr, "Hz arp pedal release and Hold chord replacement PASS")
