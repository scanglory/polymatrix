"""Recall a 0.35 voice-driven CV performance after the independent key fix."""
from pathlib import Path
import sys
from pedalboard import load_plugin
import numpy as np

old,new=[load_plugin(str(Path(bundle).resolve())) for bundle in sys.argv[1:]]
old.load_preset(str(Path(sys.argv[1]).resolve().parent/"Factory sounds"/"Steps.vstpreset"))
old.arpeggiator=True
old.route_1_input="Key gate"
old.route_1_amount=-.75
old.route_1_destination="Cutoff 1"
old.route_2_input="Key pitch"
old.route_2_amount=.7
old.route_2_destination="Cutoff 2"
old.route_3_input="Velocity"
old.route_3_amount=.5
old.route_3_destination="Cutoff 2"
state=old.raw_state
events=[(bytes([144,n,v]),t) for n,v,t in [(48,112,.01),(55,37,.03),(67,89,.05)]]
for sr in (44100,48000,96000):
    new.midi_input_channel="16"
    new.cv_mirroring="Follow active"
    new.raw_state=state
    assert new.cv_mirroring=="Legacy CV" and new.midi_input_channel=="All"
    def play(p):
        return p(events,duration=1.,sample_rate=sr,buffer_size=127)
    x=play(old)
    assert np.std(x)>.001 and np.array_equal(x,play(new))
    new.cv_mirroring="Separate"
    assert np.std(x-play(new))>.0001
    print(sr,"Hz 0.35 arpeggiated key CV migration sample-identical, separate mode distinct PASS")
