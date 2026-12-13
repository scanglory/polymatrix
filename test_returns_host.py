"""Exercise both return selectors in the six VST3 utility rows."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())
rows = [f"{kind}_{i}" for kind in ("attenuator","route") for i in (1,2,3)]
taps = ["Mixer out","VCF 1 out","VCF 2 out","Delay L","Delay R","Euro L","Euro R"]
notes = [(bytes([144,57,100]),0.)]


def setup(tap, row, gain):
    p = load_plugin(bundle)
    p.voice_mode, p.wave, p.detune = "Mono","Sine",0.
    p.amp_sustain, p.cutoff, p.resonance, p.spacing = 1.,9000.,0.,0.
    p.feedback_path, p.feedback, p.delay = "Stereo",0.,0.
    p.delay_time, p.delay_spacing, p.delay_motion = 75.,0.,0.
    for i in range(1,5):
        setattr(p,f"osc_{i}_level",.6 if i==1 else 0.)
    source = int(tap.endswith(("2 out"," R")))
    dest = 1-source
    setattr(p,f"vcf_{dest+1}_input","Silent")
    setattr(p,row+"_input","DC")
    setattr(p,row+"_amount",0. if gain else 1.)
    setattr(p,row+("_gain_return" if gain else "_input_return"),tap)
    setattr(p,row+"_audio_out",f"VCA {dest+1}")
    return p, source, dest


def play(p, dest, block=127, sr=48000):
    x = p(notes,duration=.32,sample_rate=sr,buffer_size=block)
    assert np.isfinite(x).all() and np.max(abs(x)) < 1
    return x[dest]


for i,tap in enumerate(taps):
    row = rows[i%6]
    p,source,dest = setup(tap,row,False)
    x = play(p,dest)
    q,_,_ = setup(tap,row,True)
    y = play(q,dest)
    assert np.max(abs(x-y)) < 1e-5
    assert np.std(x[-4800:]) > .001
    if tap.startswith("Delay"):
        assert np.max(abs(x[:3500])) < 1e-6
    else:
        assert np.std(x[:3000]) > .001
    saved = load_plugin(bundle)
    saved.raw_state = p.raw_state
    assert getattr(saved,row+"_input_return") == tap
    assert np.array_equal(x,play(saved,dest,512))
    if tap.startswith("Delay"):
        setattr(p,f"delay_{source+1}_input","Silent")
    elif tap.startswith("Euro"):
        setattr(p,f"vca_{source+1}_input","Silent")
    elif tap.startswith("VCF"):
        setattr(p,f"vcf_{source+1}_input","Silent")
    else:
        p.osc_1_level = 0.
    assert np.max(abs(play(p,dest))) < 1.e-6
    print(tap,row,"input, DC x gain, isolation and recall PASS",flush=True)

for sr in (44100,48000,96000):
    p,_,dest = setup("VCF 2 out",rows[0],False)
    p.attenuator_1_audio_out = "VCF 1"
    p.attenuator_1_amount = .6
    x = play(p,dest,sr=sr)
    assert np.std(x[-4000:]) > .001
    p.route_3_input_return = "VCF 2 out"
    p.route_3_amount, p.route_3_audio_out = -.6,"VCF 1"
    assert np.max(abs(play(p,dest,sr=sr))) < 1.e-6
    print(sr,"Hz VCF 2 into VCF 1, opposite return null PASS",flush=True)
