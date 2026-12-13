"""Reopen the shipped exercise without relying on a local factory bank."""
from pathlib import Path
import sys
import mido
from pedalboard import load_plugin
import numpy as np
from scipy.io import wavfile

bundle=Path(sys.argv[1]).resolve()
folder=bundle.parent/'First session'
assert (folder/'Start here.txt').is_file()
sr,ref=wavfile.read(folder/'Overpass.wav')
assert sr==48000 and ref.shape==(5*sr,2) and ref.dtype==np.float32
assert np.isfinite(ref).all() and .01<abs(ref).max()<.95
events=[]
t=0.
for msg in mido.MidiFile(folder/'Overpass.mid'):
    t+=msg.time
    if msg.type=='set_tempo':
        assert msg.tempo==468750
    if not msg.is_meta:
        events.append((bytes(msg.bytes()),t))
assert any(event[0][0]==144 for event in events)
p=load_plugin(str(bundle))
p.load_preset(str(folder/'Overpass.vstpreset'))
assert p.rack_on and p.voice_mode=='Four notes' and p.voice_allocation=='Reset + recall'
assert p.osc_2_waveform=='Triangle' and p.osc_2_range=='8 ft'
assert p.mult_1_jack_2_timing=='LFO sync' and p.mult_1_jack_3_timing=='Delay sync'
for key,v in [('weight',.24),('bite',.32),('motion_fx',.42),('bloom',.38)]:
    assert abs(float(getattr(p,key))-v)<.0001
q=load_plugin(str(bundle))
q.raw_state=p.raw_state
for unit,size in [(p,256),(q,1024)]:
    y=unit(events,duration=5.,sample_rate=sr,buffer_size=size).T
    diff=abs(y-ref)
    assert np.isfinite(diff).all() and np.max(diff)<1e-5
    print(size,'frames, extracted preset vs supplied WAV max error',float(diff.max()),'PASS')
