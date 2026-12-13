"""Verify stereo clocking, audible coloration and state through the VST3."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

plugin = str(Path(sys.argv[1]).resolve())
events = [(bytes([144,57,100]),.02),(bytes([128,57,0]),.2)]

def render(p, rate, block=127):
    y=p(events,duration=.72,sample_rate=rate,buffer_size=block)
    assert np.isfinite(y).all() and .001<np.max(abs(y))<1
    return y

for rate in (44100,48000,96000):
    p=load_plugin(plugin)
    assert p.bucket_delay=="Off"
    p.voice_mode,p.wave="Mono","Saw"
    p.detune,p.resonance,p.spacing,p.cutoff=0.,0.,0.,15000.
    p.delay_circuit,p.delay,p.delay_motion,p.feedback="Bright",1.,0.,0.
    p.delay_time,p.delay_spacing=375.,-125.
    clean=render(p,rate)
    results=[clean]
    for mode in ("BBD bright","BBD dark"):
        p.bucket_delay=mode
        q=load_plugin(plugin)
        q.raw_state=p.raw_state
        assert q.bucket_delay==mode and q.delay_circuit=="Bright"
        y=render(p,rate)
        assert np.array_equal(y,render(q,rate,512))
        hits=[np.flatnonzero(abs(ch)>1.e-6)[0]/rate for ch in y]
        assert max(abs(np.array(hits)-[.27,.395]))<.003,hits
        results.append(y)
        q.delay_circuit="Classic"
        assert np.array_equal(y,render(q,rate))
    p.bucket_delay="Off"
    assert np.array_equal(clean,render(p,rate))
    def color(y):
        x=y[1,round(rate*.42):round(rate*.54)]
        power=abs(np.fft.rfft(x*np.hanning(len(x))))**2
        hz=np.fft.rfftfreq(len(x),1/rate)
        return 10*np.log10(power[hz>2500].sum()/power[hz<800].sum())
    values=[color(y) for y in results]
    assert values[0]>values[1]+3 and values[1]>values[2]+3,values
    print(rate,"Hz upper/low band dB Bright, BBD bright, BBD dark",
          np.round(values,2),"timing, override, legacy null and recall PASS",flush=True)
