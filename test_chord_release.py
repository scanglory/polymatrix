"""Compare same-frame MIDI releases in the VST3 using solo oscillator passes."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())
keys = [48,55,60,64,72]

def render(mode, policy, order, osc=0, rate=48000, block=127, grouped=True, pedal=False, split=False):
    p = load_plugin(bundle)
    p.voice_mode = mode
    if policy.startswith("Reset"):
        p.voice_allocation = policy
    else:
        p.paraphonic_unison = policy
    if "release_chord" in p.parameters:
        p.release_chord = grouped
    p.wave, p.detune, p.amp_sustain, p.release = "Triangle", 0., 1., 1000.
    for i in range(1,5):
        setattr(p, f"osc_{i}_level", .5 if osc in (0,i) else 0.)
    events = [(bytes([144,k,100]),.025+i*.05) for i,k in enumerate(keys[:len(order)])]
    if pedal:
        events.append((bytes([176,64,127]),.3))
    for i,k in enumerate(order):
        t = .4+i*.015 if pedal else .5+int(split and i>0)/rate
        events.append((bytes([128,k,0]),t))
    if pedal:
        events.append((bytes([176,64,0]),.5))
    return p(events,duration=.82,sample_rate=rate,buffer_size=block)[0]

def tail(x):
    return float(np.std(x[28000:36000]))

if __name__ == "__main__":
    for mode,n in (("Duo",3),("Four notes",5)):
        for policy in ("Reset","Reset + recall","Paired + update","Update + recall"):
            notes=keys[:n]
            a = render(mode,policy,notes)
            b = render(mode,policy,notes[::-1])
            d = float(np.max(np.abs(a-b)))
            print(mode,policy,"order difference",d,flush=True)
            assert d==0
            # Pedalboard delivers CC64 on the block boundary. Compare two pedal passes.
            c = render(mode,policy,notes,pedal=True)
            assert np.array_equal(c,render(mode,policy,notes[::-1],pedal=True))
            assert abs(tail(c)/tail(a)-1)<.1
            assert tail(a)>.001
            assert not np.array_equal(a,render(mode,policy,notes,grouped=False))
        direct = render(mode,"Reset + recall",keys,block=240)
        pedal = render(mode,"Reset + recall",keys,block=240,pedal=True)
        assert np.array_equal(direct,pedal)
        print(mode,"block-aligned pedal up matches direct release PASS",flush=True)
    for rate in (44100,48000,96000):
        for block in (127,512):
            a=render("Four notes","Reset + recall",keys,rate=rate,block=block)
            b=render("Four notes","Reset + recall",keys[::-1],rate=rate,block=block)
            assert np.array_equal(a,b)
            print(rate,block,"fifth-key steal with reversed release PASS",flush=True)
    for osc,expected in enumerate([72,55,60,64],1):
        x=render("Four notes","Reset + recall",keys,osc)
        y=x[26400:38400]
        hz=np.argmax(abs(np.fft.rfft(y*np.hanning(len(y)),n=48000)))
        assert tail(x)>.001 and abs(hz-440*2**((expected-69)/12))<3,(osc,hz)
        print("Osc",osc,"tail Hz",hz,"expected note",expected,flush=True)
    a=render("Four notes","Reset",keys[1:]+[48],osc=2,split=True)
    assert tail(a)<.0001,tail(a)
    print("One sample earlier still closes the individual mixer gate PASS")
