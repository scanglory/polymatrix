"""Use independently patched direct rows as references for both mults."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

plugin = str(Path(sys.argv[1]).resolve())
names = [f"mult_{i}_socket_{j}" for i in (1,2) for j in range(1,5)]
events = [(bytes([144,57,100]),0.)]

def patch(p,*cables):
    for name,value in zip(names,cables+("Off",)*(8-len(cables))):
        setattr(p,name,value)

def setup(quality):
    p=load_plugin(plugin)
    assert all(getattr(p,k)=="Off" for k in names)
    p.voice_mode,p.wave,p.utility_oversampling="Mono","Sine",quality
    p.detune=p.spacing=p.resonance=0.
    p.cutoff,p.amp_sustain=7000.,1.
    for i in range(1,5):
        setattr(p,f"osc_{i}_level",0.)
    return p

def play(p,block=127):
    y=p(events,duration=.45,sample_rate=48000,buffer_size=block)
    assert np.isfinite(y).all() and abs(y).max()<1
    return y

def row(p,i,amount,source="Osc 1"):
    setattr(p,f"route_{i}_input",source)
    setattr(p,f"route_{i}_amount",amount)

for quality in (False,True):
    p=setup(quality)
    row(p,1,.5)
    row(p,2,.2,"DC")
    patch(p,"Route 1","Audio VCF 1","Audio VCF 2","Audio Noise",
          "Route 2","CV Pitch 1","CV Pitch 2","CV Pitch 3")
    q=load_plugin(plugin)
    q.raw_state=p.raw_state
    assert all(getattr(q,k)==getattr(p,k) for k in names)
    y=play(p)
    assert np.array_equal(play(q,512),y)
    for ch in y:
        tone=ch[-12000:]
        assert np.std(tone)>.001 and np.argmax(abs(np.fft.rfft(tone)))*4==440
    patch(q)
    assert abs(play(q)).max()<1e-6
    row(q,3,.5)
    q.route_1_audio_out,q.route_3_audio_out="VCF 1","VCF 2"
    q.route_2_destination="Pitch 1"
    assert np.array_equal(play(q),y)
    # Silent sources replace the normal. A destination by itself does not.
    p=setup(quality)
    p.osc_1_level=.6
    baseline=play(p)
    patch(p,"Audio VCF 1","Audio VCF 2")
    assert np.std(baseline)>.001 and np.array_equal(play(p),baseline)
    patch(p,"Atten 1","Audio VCF 1","Audio VCF 2")
    assert abs(play(p)).max()<1e-6
    p=setup(quality)
    for i,amt in enumerate((.5,-.25,.125),1):
        row(p,i,amt)
    patch(p,"Route 1","Route 2","Route 3","Audio VCF 1")
    mixed=play(p)
    patch(p)
    p.route_1_audio_out=p.route_2_audio_out=p.route_3_audio_out="VCF 1"
    assert np.std(mixed[0])>.001 and np.array_equal(play(p),mixed)
    print("4x" if quality else "1x","split, stereo pitch, 8-socket recall, idle, silence and sum PASS")

# Drive each oscillator from a different, muted oscillator. Compare the
# assembled VST3 path to a direct assignment with the same amount.
for i in range(1,5):
    for kind in ("FM","PWM"):
        p=setup(True)
        setattr(p,f"osc_{i}_waveform","Square")
        setattr(p,f"osc_{i}_level",.6)
        setattr(p,f"osc_{i}_linear_fm",95.)
        setattr(p,f"osc_{i}_pulse_depth",.23)
        setattr(p,f"osc_{i}_mod_source","Off")
        setattr(p,f"osc_{i}_pwm_source","Off")
        row(p,1,.75,"Osc "+str(i%4+1))
        row(p,2,-.25,"Osc "+str(i%4+1))
        row(p,3,.5,"Osc "+str(i%4+1))
        direct=f"osc_{i}_{kind.lower()}_utility"
        setattr(p,direct,"Route 3")
        ref=play(p)
        setattr(p,direct,"Atten 3")
        normal=play(p)
        assert np.std(ref-normal)>.0001,(i,kind)
        p.mult_1_socket_1,p.mult_1_socket_2="Route 1","Route 2"
        p.mult_1_jack_3_oscillator=f"Osc {i} {kind}"
        q=load_plugin(plugin)
        q.raw_state=p.raw_state
        assert q.mult_1_jack_3_oscillator==f"Osc {i} {kind}"
        result=play(q,512)
        assert np.array_equal(result,play(p))
        assert np.max(abs(result-ref))<.0001,(i,kind,np.max(abs(result-ref)))
        q.mult_2_socket_1="Route 1"
        q.mult_2_jack_4_oscillator=f"Osc {i} {kind}"
        assert np.array_equal(result,play(q))
        q.mult_1_jack_3_oscillator=q.mult_2_jack_4_oscillator="Off"
        assert np.array_equal(normal,play(q))
        print("Osc",i,kind,"sum, recall, duplicate, 127/512 and restored utility PASS",flush=True)
