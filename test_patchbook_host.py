"""Performance studies inspired by Moog's Dark Patchbook, pages 11 and 14."""
from pathlib import Path
from pedalboard import load_plugin
import numpy as np
import sys

bundle = str(Path(sys.argv[1]).resolve())
chord = [(bytes([144,n,105]),.025) for n in (38,45,49,54)]

def study(wheel, rate_mod, buffer=127):
    p = load_plugin(bundle)
    p.arpeggiator = True
    p.tapped_tempo = 128.
    p.wave = "Square"
    p.main_rate = 1.6
    p.aux_rate = 1.25
    p.pitch_amount = 0.
    p.cutoff_amount = 1.5
    p.cutoff = 900.
    p.route_1_input = "Main LFO"
    p.route_1_destination = "Aux rate"
    p.route_1_amount = rate_mod
    p.route_2_input = "Aux triangle"
    p.route_2_destination = "Cutoff 2"
    p.route_2_amount = .45
    p.route_3_input = "Wheel"
    p.route_3_destination = "Pitch 2"
    p.route_3_amount = .003
    p.osc_1_mod_source = "Osc 2"
    p.osc_1_linear_fm = 20.
    p.osc_1_pwm_source = "Aux LFO"
    p.osc_1_pulse_depth = .10
    audio = p([(bytes([176,1,wheel]),0.)]+chord,duration=2.,
              sample_rate=48000,buffer_size=buffer)
    assert np.isfinite(audio).all() and .001 < abs(audio).max() < 1
    return audio

dry = study(0,0.)
cross = study(0,.5)
full = study(127,.5)
assert np.array_equal(full,study(127,.5,512))
for label, a,b in (("Cross-modulation",dry,cross),("Mod wheel",cross,full)):
    delta=np.std(a-b,axis=1)
    assert min(delta) > .0001
    print(label, "stereo RMS difference", np.round(delta,6))
print("128 BPM, concurrent FM and PWM, modulated auxiliary LFO, wheel, identical 127/512 frames PASS")
