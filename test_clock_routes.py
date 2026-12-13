"""Check utility overrides with measured arpeggio pitches and wet arrivals."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())
keys = [(bytes([144,n,96]),.05+i*.01) for i,n in enumerate((57,64,69))]
jacks = ("step_clock_utility","step_reset_utility","lfo_sync_utility",
         "run_gate_utility","delay_sync_utility")

def render(p,events,sr,block):
    audio = p(events,duration=1.19,sample_rate=sr,buffer_size=block)
    assert np.isfinite(audio).all()
    return audio

for sr in (44100,48000,96000):
    p = load_plugin(bundle)
    assert all(getattr(p,name)=="Direct" for name in jacks)
    p.voice_mode,p.wave,p.detune,p.amp_sustain = "Mono","Triangle",0.,1.
    p.release,p.delay,p.feedback,p.noise = 10.,0.,0.,0.
    p.arpeggiator,p.arp_gate,p.division = True,90.,"Free"
    p.arp_rate = 4.
    p.step_clock = "External L"
    p.route_1_input,p.route_1_amount,p.aux_rate = "Aux square",1.,4.
    hz = float(p.aux_rate)
    assert abs(hz-4.) < .05,hz
    inactive = render(p,keys,sr,127)
    assert np.max(abs(inactive))<1.e-5
    p.step_clock_utility = "Route 1"
    p.lfo_sync_utility = "Route 1"
    played = render(p,keys,sr,127)
    def pitches(x):
        result=[]
        for i in (1,2,3):
            start=round((i/hz+.02)*sr)
            y=x[0,start:start+round(.11*sr)]
            assert np.std(y)>.001
            result.append(int(np.argmax(abs(np.fft.rfft(y*np.hanning(len(y)),n=sr)))))
        return result
    got=pitches(played)
    assert max(abs(a-b) for a,b in zip(got,(220,330,440)))<=2, got
    p.route_2_input,p.route_2_amount="DC",1.
    p.step_reset_utility = "Route 2"
    assert all(abs(a-220)<2 for a in pitches(render(p,keys,sr,512)))
    p.step_reset_utility = "Direct"
    p.arpeggiator = False
    p.run_gate_utility = "Route 2"
    assert pitches(render(p,keys,sr,127))==got
    p.delay_sync_utility = "Route 1"
    p.delay_source,p.independent_delay_tap = "Input L",True
    p.clock,p.left_division,p.delay_spacing = "1/4","1/8",0.
    p.delay,p.delay_circuit,p.delay_motion = 1.,"Bright",0.
    p.step_reset_utility = "Atten 3"
    q=load_plugin(bundle)
    q.raw_state=p.raw_state
    assert all(getattr(p,name)==getattr(q,name) for name in jacks)
    wet=render(p,keys,sr,127)
    assert np.array_equal(wet,render(q,keys,sr,512))
    # Measure echoes after the clock is locked, without an arpeggio.
    p.run_gate_utility,p.step_clock_utility,p.step_reset_utility="Direct","Direct","Direct"
    p.arpeggiator=False
    hit=[(bytes([144,57,96]),.7)]
    echo=render(p,hit,sr,127)
    times=[float(np.flatnonzero(abs(ch)>1.e-6)[0])/sr-.7 for ch in echo]
    assert max(abs(a-b) for a,b in zip(times,(.5/hz,1/hz)))<.003,times
    p.delay_sync_utility="Direct"
    p.delay_tempo=150.
    tap=render(p,hit,sr,127)
    tap_times=[float(np.flatnonzero(abs(ch)>1.e-6)[0])/sr-.7 for ch in tap]
    assert max(abs(a-b) for a,b in zip(tap_times,(.2,.4)))<.003,tap_times
    p.delay,p.main_rate=0.,.07
    p.route_3_input,p.route_3_destination,p.route_3_amount="Main LFO","Pitch 1",.25
    sync=render(p,hit,sr,127)
    p.lfo_sync_utility="Direct"
    assert np.std(sync-render(p,hit,sr,127))>.001
    p.lfo_sync_utility="Route 1"
    assert np.array_equal(sync,render(p,hit,sr,512))
    print(sr,"Hz arpeggio",got,"reset, run, 127/512 recall, utility delay ms",
          np.round(np.array(times)*1000,2),"tap restore ms",np.round(np.array(tap_times)*1000,2),"and audible LFO reset PASS",flush=True)
