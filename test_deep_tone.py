"""Verify scene direction, rack macros and project recall through the VST3."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

bundle=str(Path(sys.argv[1]).resolve())
events=[(bytes([144,42,108]),.02),(bytes([128,42,0]),.28),
        (bytes([144,45,108]),.33),(bytes([128,45,0]),.51)]

def scene(name):
    p=load_plugin(bundle)
    assert not p.deep_tone
    p.load_preset(str(Path(f"build/deep/Fathom {name}.vstpreset").resolve()))
    assert p.deep_tone
    return p

for rate in (44100,48000,96000):
    a,b=scene("A"),scene("B")
    assert a.tone_a_to_b==0 and b.tone_a_to_b==100
    assert a.filter_mode!=b.filter_mode and a.rack_on!=b.rack_on
    def render(p,block):
        y=p(events,duration=.8,sample_rate=rate,buffer_size=block)
        assert np.isfinite(y).all() and .001<np.max(abs(y))<1
        return y
    differences=[]
    for value in (0,25,50,75,100):
        a.tone_a_to_b=b.tone_a_to_b=float(value)
        ref=render(a,127)
        diff=np.max(abs(ref-render(b,512)))
        assert diff<1.e-4,(rate,value,diff)
        differences.append(float(diff))
        q=load_plugin(bundle)
        q.raw_state=a.raw_state
        assert q.deep_tone and q.tone_a_to_b==value
        assert np.array_equal(ref,render(q,64))
        if value==50:
            q.deep_tone=False
            assert np.std(ref-render(q,127))>.001
    print(rate,"Hz five positions A/B direction peak errors",differences,
          "64/127 recall null, 512 reverse and scope change PASS",flush=True)
    def live(block):
        p=scene("A")
        frames=[]
        for i,value in enumerate((0,25,50,75,100,0,100,0,50,25,0)):
            p.tone_a_to_b=float(value)
            changes=[(bytes([144,36,108]),.01)] if i==0 else (
                    [(bytes([128,36,0]),.02)] if i==10 else [])
            frames.append(p(changes,duration=.08,sample_rate=rate,buffer_size=block,reset=False))
        return np.concatenate(frames,axis=1)
    sweep=live(127)
    assert np.array_equal(sweep,live(512)) and np.isfinite(sweep).all()
    assert max(abs(sweep).flat)<1 and min(np.std(x) for x in np.split(sweep,11,axis=1)[:-1])>.0001
    print(rate,"Hz held bass, slow sweep and endpoint jumps across 127/512 PASS",flush=True)

p=scene("B")
p.tone_a_to_b=100.
p.weight=p.bite=p.motion_fx=p.bloom=0.
base=render(p,127)
for key in ("weight","bite","motion_fx","bloom"):
    setattr(p,key,.85)
    x=render(p,127)
    q=load_plugin(bundle)
    q.raw_state=p.raw_state
    assert np.array_equal(x,render(q,512))
    assert np.std(x-base)>.0001
    setattr(p,key,0.)
    print(key,"audible change and state recall PASS")
