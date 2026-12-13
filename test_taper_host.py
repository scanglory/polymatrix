"""Verify taper isolation across oscillator inputs, noise, and both models."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

plugin = str(Path(sys.argv[1]).resolve())
p = load_plugin(plugin)
p.voice_mode = "Mono"
p.wave = "Triangle"
p.cutoff = 10000.
p.drive = 1.
midi = [(bytes([144,57,100]),0.)]

def take(exp):
    p.mixer_taper = exp
    x = p(midi,duration=.25,sample_rate=48000,buffer_size=127)
    assert np.isfinite(x).all() and np.std(x)>.0001
    return x

inputs = [f"osc_{i}_level" for i in range(1,5)]+["noise"]
for name in inputs:
    for other in inputs:
        setattr(p,other,.5 if name==other else 0.)
    p.mixer_curve = "Symmetric"
    assert np.array_equal(take(3.),take(1.12))
    p.mixer_curve = "Asymmetric"
    a,b = take(3.),take(1.12)
    assert np.std(b)>2*np.std(a)
    setattr(p,name,1.)
    assert np.array_equal(take(3.),take(1.12))
    print(name,"partial response, symmetric null and full-level null PASS")
