"""A reset releases only pedal-owned notes on its own MIDI channel."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

plugin=str(Path(sys.argv[1]).resolve())
def take(sr,block,events):
    p=load_plugin(plugin)
    p.voice_mode='Four notes'
    p.voice_allocation='Reset + recall'
    p.wave='Triangle'
    p.amp_sustain=1.
    p.delay,p.release=0.,24.
    midi=[(bytes(msg), (round(t*sr)+.25)/sr) for t,*msg in events]
    y=p(midi,duration=.9,sample_rate=sr,buffer_size=block)
    assert np.isfinite(y).all()
    return y

for sr,block in [(48000,127),(44100,512),(96000,64)]:
    def render(events):
        return take(sr,block,events)
    chord=[[.02+i*.03,144,k,96] for i,k in enumerate((48,55,60,64,72))]
    down=chord+[[.19,176,64,127],[.22,128,72,0]]
    end=[[.52+i*.02,128,k,0] for i,k in enumerate((48,55,60,64))]
    expected=render(down+[[.35,176,64,0]]+end)
    stuck=render(down+end)
    reset=render(down+[[.35,176,121,0]]+end)
    assert abs(expected[:,-sr//10:]).max()<1e-4 and abs(stuck[:,-sr//10:]).max()>.005
    assert np.array_equal(expected,reset),('pedal reset mismatch',sr,block,abs(reset-expected).max())
    assert np.array_equal(stuck,render(down+[[.35,177,121,0]]+end))
    # Channel two owns another key via its own pedal when channel one resets.
    both=down+[[.23,177,64,127],[.25,145,79,90],[.28,129,79,0]]
    def two(cc):
        return render(both+[[.35,176,cc,0]]+end+[[.66,177,cc,0]])
    actual=two(121)
    assert np.array_equal(actual,two(64))
    assert abs(actual[:,int(.61*sr):int(.65*sr)]).max()>.005
    assert abs(actual[:,-sr//10:]).max()<1e-4
    print(sr,block,'fifth-note steal, reset vs pedal lift, channel isolation and two pedals exact PASS',flush=True)
