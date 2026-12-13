"""Report host-dependent controller placement on the exported Turnaround score."""
from pathlib import Path
import sys
import mido
import numpy as np
import pedalboard

bundle=Path(sys.argv[1]).resolve()
folder=Path("build/turnaround").resolve()
events=[]
t=0.
for msg in mido.MidiFile(folder/"Turnaround.mid"):
    t+=msg.time
    if not msg.is_meta:
        events.append((bytes(msg.bytes()),t))
first=next(time for msg,time in events if msg[0]==176 and msg[1]==94)
print("Pedalboard",pedalboard.__version__)
for rate in (44100,48000,96000):
    for block in (127,512):
        def render(name):
            p=pedalboard.load_plugin(str(bundle))
            p.load_preset(str(folder/f"Turnaround {name}.vstpreset"))
            return p(events,duration=3.75,sample_rate=rate,buffer_size=block).T
        def read(name):
            return np.fromfile(folder/f"{name}{rate}-{block}.f32",dtype="<f4").reshape(-1,2)
        def onset(source):
            delta=abs(source("Moving")-source("Fixed"))
            assert np.isfinite(delta).all() and delta.max()>.01
            return np.flatnonzero((delta>0).any(axis=1))[0]
        juce,pedal=onset(read),onset(render)
        print(rate,block,"CC94 requested",round(first*rate,3),
              "first changed audio sample JUCE",juce,"Pedalboard",pedal,flush=True)
