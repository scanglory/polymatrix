"""Measure the exported starter by reloading the actual VST3 preset."""
from pathlib import Path
from zipfile import ZipFile
from tempfile import TemporaryDirectory
import sys
import numpy as np
from pedalboard import load_plugin
from playing_defaults import apply

bundle = str(Path(sys.argv[1]).resolve())
source = Path("build/independent/Trace.vstpreset").resolve()
key = [(bytes([144,60,100]),.05)]

def pitch(signal,t):
    x = signal[round((t-.025)*sr):round((t+.025)*sr)]
    i = np.flatnonzero((x[:-1]<0)&(x[1:]>=0))
    assert len(i)>4
    crossings = i-x[i]/(x[i+1]-x[i])
    return 69+12*np.log2(sr/np.mean(np.diff(crossings))/440.)

def open_patch():
    p = load_plugin(bundle)
    p.load_preset(str(starter))
    p.voice_mode,p.wave,p.detune = "Mono","Sine",0.
    p.cutoff,p.amp_sustain,p.attack = 16000.,1.,2.
    return p

def render(p,events,length):
    q=load_plugin(bundle)
    q.raw_state=p.raw_state
    x=p(events,duration=length,sample_rate=sr,buffer_size=127)
    y=q(events,duration=length,sample_rate=sr,buffer_size=512)
    assert np.isfinite(x).all() and np.array_equal(x,y)
    return x

with TemporaryDirectory() as tmp:
    with ZipFile("build/Bentriarch-Strata.zip") as z:
        assert z.testzip() is None and len(z.namelist())==9
        starter = Path(tmp)/"Playing defaults.vstpreset"
        starter.write_bytes(z.read(starter.name))
    for sr in (44100,48000,96000):
        p = open_patch()
        p.glide,p.release = 400.,1500.
        slide = [(bytes([144 if n>0 else 128,abs(n),100]),t) for t,n in
                 [(0,60),(.2,66),(.21,-60),(.35,-66)]]
        y=render(p,slide,.75)[0]
        # Measure rate clear of the onset and the smoothed oscillator tail.
        notes = [pitch(y,t) for t in (.25,.32,.6)]
        assert abs((notes[1]-notes[0])/.07-30)<1 and abs(notes[2]-64.5)<.05,notes
        p=open_patch()
        p.osc_1_level=p.osc_3_level=p.osc_4_level=0.
        p.osc_2_level=1.
        p.parameters["osc_2_tune"].raw_value=1.
        tuned=pitch(render(p,key,.35)[0],.25)
        assert abs(tuned-67)<.08,tuned
        p=open_patch()
        p.tapped_tempo,p.delay_source=120.,"Arp / Tap"
        p.clock,p.left_division="1/8","1/8"
        p.delay,p.feedback,p.delay_motion=1.,0.,0.
        p.route_1_input,p.route_1_destination,p.route_1_amount="DC","Time 2",.2
        y=render(p,key,.55)
        times=[np.flatnonzero(abs(ch)>1.e-6)[0]/sr-.05 for ch in y]
        assert np.max(abs(np.array(times)-[.25,.375]))<.003,times
        p=open_patch()
        p.arpeggiator,p.division,p.arp_rate=True,"Free",4.
        y=render(p,key,.5)[0]
        first=np.flatnonzero(abs(y)>1.e-6)[0]/sr
        assert abs(first-.25)<.003,first
        p=open_patch()
        p.velocity_target,p.velocity_depth,p.cutoff="Cutoff",.5,340.
        x=render(p,[(bytes([144,60,32]),0.)],.25)
        p.velocity_curve="Linear"
        # Base maps a velocity of 32 to 26 at the receiver.
        assert np.array_equal(x,render(p,[(bytes([144,60,26]),0.)],.25))
        assert np.std(x-render(p,[(bytes([144,60,32]),0.)],.25))>1.e-6
        print(sr,"Hz held and released slide",np.round(notes,3),"tune",round(tuned,3),
              "delay ms",np.round(np.array(times)*1000,2),"grid",round(first,5),
              "Base velocity and 127/512 recall PASS",flush=True)
        p=load_plugin(bundle)
        p.load_preset(str(source))
        apply(p)
        p.arp_rate=4.
        y=render(p,key,.65)[0]
        assert abs(pitch(y,.35)-60)<.1
        p.sequence_keyboard="Middle C"
        assert abs(pitch(render(p,key,.65)[0],.35)-48)<.1
        print(sr,"Hz first-note versus middle C transposition PASS",flush=True)
        for hz in (8,10):
            period=4/hz
            p=open_patch()
            p.arpeggiator,p.division,p.arp_gate=True,"1/4",85.
            p.step_clock_utility="Route 1"
            p.route_1_input,p.route_1_amount,p.aux_rate="Aux square",1.,float(hz)
            y=render(p,key+[(bytes([144,67,100]),.06)],1.22)[0]
            # The clock starts at zero, before the first key. Four pulses later
            # the next quarter boundary starts the first note.
            onset = np.flatnonzero(abs(y)>1.e-6)[0]/sr
            assert abs(onset-period)<.003,onset
            values=[pitch(y,t*period) for t in (1.2,1.68,2.24)]
            assert max(abs(np.array(values)-[60,60,67]))<.1,values
            print(sr,"Hz four pulses per quarter from a routed",hz,"Hz square",
                  np.round(values,3),"PASS",flush=True)
