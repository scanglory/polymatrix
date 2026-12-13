"""Recover sounding MIDI pitch from rising crossings in the packaged VST3."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())


def play(events, sr, block=127, **params):
    p = load_plugin(bundle)
    p.voice_mode, p.wave, p.detune = "Mono", "Sine", 0.
    p.cutoff, p.amp_sustain, p.release = 16000., 1., 2000.
    for key, value in params.items():
        setattr(p, key, value)
    q = load_plugin(bundle)
    q.raw_state = p.raw_state
    for key in ("mono_priority", "glide_type", "gated_glide"):
        assert getattr(q, key) == getattr(p, key)
    midi = [(bytes([144 if n > 0 else 128, abs(n), 100]), t) for t,n in events]
    x = q(midi, duration=1., sample_rate=sr, buffer_size=block)[0]
    assert np.isfinite(x).all()
    return x


def pitch(x, center, sr):
    y = x[round((center-.024)*sr):round((center+.024)*sr)]
    i = np.flatnonzero((y[:-1] < 0) & (y[1:] >= 0))
    assert len(i) > 4
    t = i-y[i]/(y[i+1]-y[i])
    return 69 + 12*np.log2(sr/np.mean(np.diff(t))/440.)


keys = [(0.,60),(.2,72),(.4,67),(.6,-60),(.8,-72)]
slide = [(0.,60),(.2,66),(.21,-60),(.35,-66)]
for rate in (44100,48000,96000):
    for mode, expected in (("Last note",[60,72,67,67,67]), ("Low note",[60,60,60,67,67]),
                           ("High note",[60,72,72,72,67])):
        x = play(keys,rate,mono_priority=mode)
        measured = [pitch(x,t,rate) for t in (.12,.32,.52,.72,.92)]
        print(rate,mode,np.round(measured,2),flush=True)
        assert np.max(np.abs(np.subtract(measured,expected))) < .1
    for shape,gate,target in (("Fixed time",False,63),("Fixed rate",False,66),
                              ("Exponential",False,65.58),("Fixed time",True,62.25)):
        params = dict(glide=400., glide_type=shape, gated_glide=gate)
        x = play(slide,rate,**params)
        mid,end = [pitch(x,t,rate) for t in (.4,.75)]
        print(rate,shape,"gated",gate,"mid and tail",round(mid,2),round(end,2),flush=True)
        assert abs(mid-target) < .3 and abs(end-(target if gate else 66)) < .12
        if gate:
            assert np.max(abs(x-play(slide,rate,512,**params))) < 2e-5
    print(rate, "Hz priority, glide, gate, recall and buffer check PASS",flush=True)
