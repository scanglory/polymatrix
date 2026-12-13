"""Play the filters alone with both oscillator feeds disconnected."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

plugin = str(Path(sys.argv[1]).resolve())


def render(p, note, block=127):
    y = p([(bytes([144,note,100]),0.)], duration=1., sample_rate=48000, buffer_size=block)
    assert np.isfinite(y).all() and np.max(abs(y)) < 1
    return y[:, -12000:]


def check(x, hz):
    idx = np.flatnonzero((x[:-1]<0) & (x[1:]>=0))
    t = idx - x[idx]/(x[idx+1]-x[idx])
    assert np.std(x)>.001 and len(t)>20
    actual = 48000*(len(t)-1)/(t[-1]-t[0])
    assert abs(1200*np.log2(actual/hz)) < 7, (actual,hz)


for mode in ("Series HP / LP","Parallel HP + LP","Stereo LP / LP"):
    p = load_plugin(plugin)
    assert not p.resonance_boost
    for i in range(1,5):
        setattr(p,f"osc_{i}_level",0.)
    p.filter_mode = mode
    p.resonance_link = "Independent"
    p.resonance, p.resonance_2 = 1., 0.
    p.spacing, p.cutoff, p.amp_sustain, p.key_tracking = 0., 440., 1., 1.
    p.vcf_1_input = "Silent"
    if not mode.startswith("Series"):
        p.vcf_2_input = "Silent"
    assert np.max(abs(render(p,57)))<1e-5
    p.resonance_boost = True
    q = load_plugin(plugin)
    q.raw_state = p.raw_state
    assert q.resonance_boost
    for note in (45,57,69):
        y = render(p,note)
        assert np.array_equal(y,render(q,note,512))
        check(y[0],float(p.cutoff)*2**((note-57)/12))
    if mode.startswith("Stereo"):
        assert np.max(abs(y[1]))<1e-5
        p.spacing, p.resonance_2 = 1., 1.
        a,b = render(p,57)
        check(a,2*float(p.cutoff))
        check(b,float(p.cutoff))
    print(mode,"silent source, tracking, reload and block size PASS")
