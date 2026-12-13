"""Patch the real VST3 clock into gain and signal inputs, including restored states."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

plugin = str(Path(sys.argv[1]).resolve())
notes = [(bytes([144, 57, 100]), 0.)]
rows = [kind+"_"+str(i) for kind in ("attenuator","route") for i in (1,2,3)]

def setup():
    p = load_plugin(plugin)
    p.voice_mode, p.wave, p.detune = "Mono","Sine",0.
    p.amp_sustain, p.attack, p.release, p.delay = 1.,2.,14.,0.
    p.always_send_clock, p.clock_output_pulses, p.tapped_tempo = True, "4 PPQN",120.
    return p

def render(p, sr=48000, block=127):
    a = p(notes, duration=.5, sample_rate=sr, buffer_size=block)
    assert np.isfinite(a).all() and abs(a).max()<1
    return a

for idx,row in enumerate(rows):
    for field in ("input","gain"):
        p=setup()
        link = row+"_"+field+"_link"
        assert getattr(p,link)=="Direct"
        setattr(p,row+"_amount",1. if field=="input" else 0.)
        setattr(p,row+"_"+field+"_return","Euro R")
        setattr(p,link,"Clock Out")
        if idx<3:
            p.amp_trigger="Attenuator "+str(idx+1)
        else:
            p.amp_trigger_route="Route "+str(idx-2)
        q=load_plugin(plugin)
        q.raw_state=p.raw_state
        assert getattr(q,link)=="Clock Out"
        x=render(p)
        assert np.array_equal(x,render(q,block=512))
        for part in np.split(x,4,axis=1):
            assert np.std(part[:,:600])>.001 and np.std(part[:,-600:])<.0001
        q.always_send_clock=False
        assert abs(render(q)).max()<1e-6
    print(row,"clock overrides return, 4 pulses, input and gain, stop and reload PASS",flush=True)

for sr in (44100,48000,96000):
    p=setup()
    p.route_3_input_link, p.route_3_amount="Clock Out",1.
    p.attenuator_2_gain_link, p.attenuator_2_amount="Route 3",0.
    p.route_1_input_link, p.route_1_amount="Atten 2",1.
    p.amp_trigger_route="Route 1"
    q=load_plugin(plugin)
    q.preset_data=p.preset_data
    x=render(p,sr)
    assert np.array_equal(x,render(q,sr,512)) and np.std(x)>.001
    q.attenuator_2_gain_link="Direct"
    assert abs(render(q,sr)).max()<1e-6
    print(sr,"Hz Clock Out to Route 3 to Atten 2 gain to Route 1 to amp, unplug and preset PASS",flush=True)
