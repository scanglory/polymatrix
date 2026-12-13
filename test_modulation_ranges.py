"""Direct VST3 comparisons against 0.33, using the same MIDI in both builds."""
import sys
from pathlib import Path
from pedalboard import load_plugin
import numpy as np

old, new = (str(Path(p).resolve()) for p in sys.argv[1:])
def render(p, bend=0):
    events = [(bytes([144,57,110]),0.),(bytes([224,0,64+bend]),.035)]
    return p(events,duration=.45,sample_rate=sr,buffer_size=127)

def configure(path, mode):
    p=load_plugin(path)
    p.wave="Saw"
    p.voice_mode="Mono"
    p.cutoff=1600.
    p.spacing=p.resonance=p.detune=0.
    if mode=="square":
        p.main_shape="Square"
        p.main_rate=7.
        p.route_1_input="Main LFO"
    if mode=="aux":
        p.aux_rate=520.
        p.route_2_input="DC"
        p.route_2_destination="Aux rate"
        p.route_2_amount=.5
        p.route_1_input="Aux square"
    if mode=="noise":
        p.noise_high_pass=8000.
        p.route_1_input="Noise"
    if mode:
        p.route_1_destination="Cutoff 1"
        p.route_1_amount=.6
    return p

for sr in (44100,48000,96000):
    for mode,key,value in [("square","unipolar_square",True),
                           ("noise","filter_noise_out",True),
                           ("aux","extend_aux_cv",True)]:
        a=configure(old,mode)
        b=configure(new,mode)
        if mode!="square":
            assert getattr(b,key)
        setattr(b,key,value)
        state=b.raw_state
        x,y=render(a),render(b)
        assert np.std(x-y)>.0001,mode
        b.raw_state=a.raw_state
        assert not getattr(b,key) and np.array_equal(render(b),x),mode
        b.raw_state=state
        assert getattr(b,key) and np.array_equal(render(b),y),mode
    print(sr,"Hz square, noise and extended rate audible, 0.33 and new recall exact PASS",flush=True)
    for st in (0,2,7,12):
        p=configure(new,None)
        p.wave="Sine"
        p.pitch_bend_range=f"{st} st" if st else "Off"
        for bend in (-64,32):
            audio=render(p,bend)[0,-sr//4:]
            spectrum=abs(np.fft.rfft(audio*np.hanning(len(audio)),n=sr*4))
            hz=np.argmax(spectrum)/4
            expected=220*2**(st*bend/64/12)
            assert abs(hz-expected)<.5,(st,bend,hz,expected)
    print(sr,"Hz pitch bend off, 2, 7 and 12 semitones, both directions PASS",flush=True)
