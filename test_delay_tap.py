"""Measure independent delay clock, CV range and arpeggiator isolation."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

plugin = str(Path(sys.argv[1]).resolve())
events = [(bytes([144,60,100]),.05),(bytes([128,60,0]),.1)]

def check(p,rate,expected):
    q = load_plugin(plugin)
    q.raw_state = p.raw_state
    for name in ("delay_tempo","independent_delay_tap","long_delay","clock",
                 "delay_source","left_division","tapped_tempo","delay_time_cv"):
        assert getattr(p,name)==getattr(q,name),name
    def render(synth,block):
        return synth(events,duration=max(expected)+.15,sample_rate=rate,buffer_size=block)
    y = render(p,127)
    assert np.isfinite(y).all() and np.array_equal(y,render(q,512))
    hits = []
    for ch,t in zip(y,expected):
        hit = np.flatnonzero(abs(ch)>1.e-6)[0]/rate-.05
        assert abs(hit-t)<.003,(hit,t)
        hits.append(round(float(hit*1000),2))
    print(rate,"Hz wet L/R times ms",hits,"state and 127/512 replay PASS",flush=True)

for rate in (44100,48000,96000):
    p = load_plugin(plugin)
    assert not p.long_delay and not p.independent_delay_tap
    p.delay_circuit,p.delay,p.delay_motion,p.feedback="Bright",1.,0.,0.
    p.tapped_tempo,p.delay_tempo=128.,150.
    p.clock,p.left_division="1/8","Dotted 1/8"
    p.independent_delay_tap=True
    check(p,rate,(.3,.2))
    p.tapped_tempo,p.delay_tempo=150.,75.
    p.clock,p.left_division="1/4","1/8"
    p.delay_source="Arp / Tap"
    p.independent_delay_tap=True
    check(p,rate,(.4,.8))
    p.independent_delay_tap=False
    check(p,rate,(.2,.4))
    p.delay_source="Input R"
    p.independent_delay_tap=True
    p.delay_time_cv="CV steps"
    p.route_1_input,p.route_1_destination,p.route_1_amount="DC","Time 2",.2
    check(p,rate,(.4,1.2))
    p.clock="Free"
    p.delay_time,p.delay_spacing=780.,0.
    p.route_1_amount=1.
    p.long_delay=True
    check(p,rate,(.78,3.))
    p.long_delay=False
    check(p,rate,(.78,.78))

p=load_plugin(plugin)
p.arpeggiator=True
p.tapped_tempo,p.delay_tempo=150.,75.
p.delay_source,p.clock="Arp / Tap","1/4"
p.delay=0.
def dry():
    return p([(bytes([144,n,100]),0.) for n in (52,59,64)],duration=1.5,sample_rate=48000,buffer_size=127)
a=dry()
p.independent_delay_tap=True
assert np.std(a)>.001 and np.array_equal(a,dry())
print("Arpeggiator audio unchanged with independent delay tap PASS")
