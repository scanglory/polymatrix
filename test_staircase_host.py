"""Detect the first changed audio sample at a known staircase clock edge."""
import sys
from pathlib import Path
import numpy as np
from pedalboard import load_plugin

plugin=str(Path(sys.argv[1]).resolve())
notes=[(bytes([144,57,100]),0.)]

def setup(swing,shape="Staircase"):
    p=load_plugin(plugin)
    p.voice_mode,p.wave,p.detune="Mono","Saw",0.
    p.cutoff,p.resonance,p.attack,p.amp_sustain=1800.,.15,3.,1.
    p.main_shape,p.wheel_floor,p.pitch_amount,p.cutoff_amount=shape,1.,0.,2.
    p.main_rate,p.swing,p.tapped_tempo,p.division=1.5,swing,120.,"1/16"
    assert p.swing==swing and not p.arpeggiator
    return p

def render(p,sr,block=127):
    y=p(notes,duration=.52,sample_rate=sr,buffer_size=block)
    assert np.isfinite(y).all() and .0001<np.std(y) and abs(y).max()<1
    return y

for sr in (44100,48000,96000):
    straight=render(setup(50),sr)
    swung=setup(64)
    recall=load_plugin(plugin)
    recall.raw_state=swung.raw_state
    y=render(swung,sr)
    assert np.array_equal(y,render(recall,sr,512))
    waiting=setup(64)
    waiting.step_clock="External L"
    z=render(waiting,sr)
    for signal,t in ((straight,.125),(y,.16)):
        first=np.flatnonzero(np.any(signal!=z,axis=0))
        # Test the clock itself sample-exactly in staircase_test.cpp.
        # Audio travels through parameter slew and the ladder filter.
        # Require exact silence in the difference until the intended edge
        # and a measurable change within 0.1 ms afterwards.
        assert len(first), (sr,t,"no response")
        delay=first[0]-int(np.ceil(sr*t))
        assert 0<=delay<=sr*.0001,(sr,t,delay)
        print(sr,"Hz",t*1000,"ms edge, first changed audio sample",first[0],"lag",delay)
    assert np.array_equal(render(setup(50,"Sine"),sr),render(setup(64,"Sine"),sr))
    print(sr,"Hz 125 and 160 ms edge responses, silent clock hold, Sine null, block recall PASS",flush=True)
