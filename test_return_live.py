"""Compare live source automation in an uninterrupted VST3 note at two block sizes."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

path = str(Path(sys.argv[1]).resolve())


def run(rate, quality, control, block):
    p = load_plugin(path)
    p.voice_mode, p.wave, p.detune = "Mono","Sine",0.
    p.amp_sustain, p.cutoff, p.resonance, p.spacing = 1.,1800.,0.,0.
    for i in range(1,5):
        setattr(p,f"osc_{i}_level",.6 if i==1 else 0.)
    p.utility_oversampling = quality
    p.attenuator_1_input = "DC" if control else "Osc 1"
    p.attenuator_1_control = "Osc 1" if control else "Off"
    p.attenuator_1_amount = 0. if control else .7
    p.attenuator_1_audio_out = "VCA 1"
    key = "attenuator_1_gain_return" if control else "attenuator_1_input_return"
    takes = []
    for i,tap in enumerate(("Direct","VCF 2 out","Direct","Euro R","Mixer out","Direct")):
        setattr(p,key,tap)
        events = [(bytes([144,42,100]),0.)] if not i else []
        x = p(events,duration=.125,sample_rate=rate,buffer_size=block,reset=i==0)
        assert np.isfinite(x).all() and .001 < np.std(x[0]) and np.max(abs(x)) < 1
        takes.append(x[0])
    normal = np.max(abs(np.diff(takes[0][-rate//30:])))
    peak = np.max(abs(np.diff(np.concatenate(takes)[rate//12:])))
    assert peak <= 1.6*normal, (rate,control,quality,normal,peak)
    return np.concatenate(takes),peak/normal


for sr in (44100,48000,96000):
    for oversample in (False,True):
        for gain in (False,True):
            audio,ratio = run(sr,oversample,gain,127)
            other,_ = run(sr,oversample,gain,512)
            assert np.array_equal(audio,other)
            print(sr,"4x" if oversample else "1x","gain" if gain else "input",
                  "peak step / steady",round(float(ratio),3),"127 vs 512 identical PASS",flush=True)
