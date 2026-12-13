"""Measure gate replacement, velocity accents, ratchets and state recall."""
from pathlib import Path
import sys
from pedalboard import load_plugin
import numpy as np

bundle = str(Path(sys.argv[1]).resolve())
path = Path("build/independent/Flare-Gates.vstpreset").resolve()
events = [(bytes([144,k,100]),0.) for k in (54,61,66,69)]
velocities = [115,64,0,110,70,0,88,64,112,0,61,104,0,120,73,0]
for sr in (44100,48000,96000):
    p = load_plugin(bundle)
    assert p.filter_trigger_route == p.amp_trigger_route == "Direct"
    p.load_preset(str(path))
    assert p.filter_trigger_route == "Route 2" and p.amp_trigger_route == "Route 1"
    assert p.pattern_cv_only and p.sequence_keyboard == "Independent"
    def play(unit,block=127):
        y = unit(events,duration=1.875,sample_rate=sr,buffer_size=block).T
        assert np.isfinite(y).all() and abs(y).max()<1
        return y.astype(float)
    q = load_plugin(bundle)
    q.raw_state = p.raw_state
    x = play(p)
    assert np.array_equal(x,play(q,512))
    # Use the same signal on route three to isolate the selector from the DSP.
    q.route_3_input,q.route_3_amount = "Step gate",1.
    q.amp_trigger_route = "Route 3"
    assert np.array_equal(x,play(q,64))
    q.route_3_amount = 0.
    assert abs(play(q)).max()<1.e-5
    q.amp_trigger_route = "Direct"
    assert np.std(play(q))>.001
    p.filter_trigger,p.filter_trigger_route = "Silent","Direct"
    dry = play(p)
    p.filter_trigger_route = "Route 3"
    p.route_3_input,p.route_3_control,p.route_3_amount = "Step gate","Step velocity",-.45
    assert np.array_equal(x,play(p,512))
    step = sr*1.875/16
    def rms(a,i,lo,hi):
        return np.std(a[round((i+lo)*step):round((i+hi)*step)])
    attacks,accents = [],[]
    for i,v in enumerate(velocities):
        if rms(x,i,.08,.30) > .0005:
            attacks.append(i)
        if rms(x-dry,i,.08,.30) > .0001:
            accents.append(i)
    assert attacks == [i for i,v in enumerate(velocities) if v], attacks
    assert accents == [i for i,v in enumerate(velocities) if v>93], accents
    # The release ends at .32 of the step plus 20 ms, just before the midpoint.
    assert rms(x,11,.56,.75)>.001 and rms(x,11,.493,.499)<.0005
    print(sr,"Hz amp steps",attacks,"filter accents",accents,
          "double hit, silent override, keyboard restore and 64/127/512 recall PASS",flush=True)
