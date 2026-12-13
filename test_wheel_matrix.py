"""Off stops pitch motion while retaining independent patch-bay wheel control."""
from pathlib import Path
import sys
from pedalboard import load_plugin
import numpy as np

bundle=str(Path(sys.argv[1]).resolve())
p=load_plugin(bundle)
p.voice_mode="Mono"
p.pitch_bend_range="Off"
p.cutoff=950.
p.wave="Saw"
events=[(bytes([144,57,110]),0.)]
def pair():
    return [p(events+[(bytes([224,0,x]),.08)],duration=.4,sample_rate=48000,buffer_size=127)
            for x in (64,32)]
a,b=pair()
assert np.array_equal(a,b)
p.bend_to_cutoff=.75
a,b=pair()
assert np.array_equal(a[:,:3000],b[:,:3000])
assert np.std(a[:,7000:]-b[:,7000:])>.001
print("Wheel with pitch off, dry null and independent cutoff modulation PASS")
