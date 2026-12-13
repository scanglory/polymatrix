"""Check key and pattern source identity and channel ownership on VST3 audio."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

plugin=str(Path(sys.argv[1]).resolve())
p=load_plugin(plugin)
assert p.cv_mirroring=="Separate" and p.midi_input_channel=="All"
seed=str(Path("build/independent/Trace.vstpreset").resolve())
p.load_preset(seed)
assert p.cv_mirroring=="Separate"
initial=p.raw_state
events=[(bytes([144,68,41]),.02),(bytes([144,63,81]),.2),
        (bytes([128,63,0]),.36),(bytes([128,68,0]),.91)]
def take(mode,run,source,block=127):
    p.raw_state=initial
    p.arpeggiator=run
    p.pattern_cv_only=True
    p.cv_mirroring=mode
    p.route_1_input=source
    p.route_1_amount=.63
    p.route_1_destination="Cutoff 1"
    p.cutoff=300.
    state=p.raw_state
    p.cv_mirroring="Legacy CV"
    p.raw_state=state
    assert p.cv_mirroring==mode
    a=p(events,duration=1.,sample_rate=sr,buffer_size=block)
    assert np.isfinite(a).all() and np.std(a)>.0001
    return a

for sr in (44100,48000,96000):
    for key,step in (("Key pitch","Step pitch"),("Key gate","Step gate"),("Velocity","Step velocity")):
        for run in (False,True):
            src,dst,mode=(step,key,"Steps to keys") if run else (key,step,"Keys to steps")
            direct=take("Separate",run,src)
            isolated=take("Separate",run,dst)
            assert np.std(direct-isolated)>.0001,(sr,src,dst,run)
            assert np.array_equal(direct,take(mode,run,dst)),(sr,src,dst,mode)
            assert np.array_equal(direct,take("Follow active",run,dst,512))
            assert np.array_equal(isolated,take("Keys to steps" if run else "Steps to keys",run,dst))
    print(sr,"Hz mirrored pitch, gate and velocity equal direct routing, inverse isolated, 127/512 and state PASS",flush=True)
