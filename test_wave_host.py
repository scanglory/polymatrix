"""Compare utility routes with reference patches in the loaded VST3."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())
rows = [("Atten " + str(i), f"attenuator_{i}") for i in range(1,4)] + [
    ("Route " + str(i), f"route_{i}") for i in range(1,4)]

def patch():
    p = load_plugin(bundle)
    assert p.osc_1_fm_utility == p.osc_1_pwm_utility == "Direct"
    assert not p.free_wave_outputs
    p.voice_mode, p.wave, p.osc_1_waveform = "Mono", "Sine", "Square"
    p.detune = p.resonance = p.spacing = 0.
    p.amp_sustain, p.cutoff = 1., 9000.
    p.osc_2_tune = 701.
    p.osc_2_level = p.osc_3_level = p.osc_4_level = 0.
    p.osc_1_linear_fm, p.osc_1_pulse_depth = 60., .12
    return p

def play(p,block=127):
    y = p([(bytes([144,57,100]),.02)],duration=.36,sample_rate=48000,buffer_size=block)
    assert np.isfinite(y).all() and .001 < abs(y).max() < 1
    return y

p = patch()
p.osc_1_mod_source = "Osc 2"
ref = play(p)
p.osc_1_pwm_source = "Off"
fm = play(p)
p.osc_1_mod_source, p.osc_1_pwm_source = "Off","Osc 2"
pwm = play(p)
assert np.std(ref-fm)>.001 and np.std(ref-pwm)>.001
for label,row in rows:
    p = patch()
    setattr(p,row+"_input","Osc 2")
    setattr(p,row+"_amount",1.)
    p.osc_1_fm_utility = label
    assert np.array_equal(play(p),ref),label
    p.osc_1_pwm_source = "Off"
    assert np.array_equal(play(p),fm)
    p.osc_1_pwm_utility = label
    p.free_wave_outputs = True
    q = load_plugin(bundle)
    q.raw_state = p.raw_state
    assert q.osc_1_fm_utility == q.osc_1_pwm_utility == label and q.free_wave_outputs
    assert np.array_equal(play(q,512),ref)
    q.osc_1_fm_utility = "Direct"
    assert np.array_equal(play(q),pwm)
    print(label,"FM, PWM, Follow FM, simultaneous recall, 127/512 and master isolation PASS",flush=True)

p = patch()
p.attenuator_1_input,p.attenuator_1_amount = "Osc 2",1.
p.osc_1_fm_utility = "Atten 2"
assert np.array_equal(play(p),ref)
p.osc_3_pwm_utility = "Atten 1"
assert np.array_equal(play(p),play(patch()))
p.osc_3_pwm_utility = "Direct"
assert np.array_equal(play(p),ref)
print("Silent Osc 3 PWM patch breaks the attenuator normal and unplug restores it PASS")
# DC has a lasting effect on width. The AC-coupled FM jack rejects it.
p = patch()
p.osc_1_pwm_source = "Off"
p.attenuator_1_amount = .5
p.osc_1_fm_utility = "Atten 1"
p.osc_1_pwm_utility = "Atten 1"
a=play(p)
p.osc_1_pwm_utility="Direct"
b=play(p)
assert np.std((a-b)[:,-4800:])>.005
print("Steady PWM remains audible alongside AC-coupled FM PASS")
p.osc_1_linear_fm=180.
p.osc_1_waveform="Sine"
x=p([(bytes([144,57,100]),0.)],duration=1.5,sample_rate=48000,buffer_size=127)[0]
def peak(y):
    return np.argmax(abs(np.fft.rfft(y*np.hanning(len(y)),n=48000)))
onset,steady=peak(x[:2400]),peak(x[-24000:])
print("DC into linear FM, first 50 ms and settled peak Hz",onset,steady)
assert onset>245 and steady==220
