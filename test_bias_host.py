"""Verify that a constant patch changes distortion before the stereo DC blocker."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

plugin = str(Path(sys.argv[1]).resolve())

def run(sr, amount, dc=True):
    p=load_plugin(plugin)
    p.voice_mode="Mono"
    p.wave="Sine"
    p.detune=p.resonance=p.spacing=p.delay=0.
    p.amp_sustain=1.
    p.cutoff=9000.
    p.osc_1_level=.85
    p.osc_2_level=p.osc_3_level=p.osc_4_level=0.
    p.mixer_curve="Asymmetric"
    p.noise=1.
    p.attenuator_1_input="DC"
    p.attenuator_1_amount=amount
    p.attenuator_1_audio_out="Noise"
    p.mixer_dc_coupling=dc
    x=p([(bytes([144,57,100]),0.)],duration=1.5,sample_rate=sr,buffer_size=127)
    assert np.isfinite(x).all() and np.max(abs(x))<1.
    return x[0,-sr:].astype(float)

def h2(x):
    spectrum=abs(np.fft.rfft(x*np.hanning(len(x))))
    assert np.argmax(spectrum)==220
    return 20*np.log10(spectrum[440]/spectrum[220])

for rate in (44100,48000,96000):
    a,b,c=[run(rate,v) for v in (-.25,0.,.25)]
    off=run(rate,.25,False)
    levels=list(map(h2,(a,b,c,off)))
    print(rate,"Hz second harmonic dBc at -25%, 0%, +25%, +25% blocked",np.round(levels,2),flush=True)
    assert abs(levels[1]-levels[3])<.15
    assert max(levels[:3])-min(levels[:3])>6
    assert max(abs(x.mean()) for x in (a,b,c,off))<1e-4
    print("Stereo master left mean and mixer bias harmonic contrast PASS",flush=True)

# Use the mixer as a DC summer and send its output back to oscillator pitch.
# Listen to the raw oscillator through a different VCA path to avoid feedback.
for dc,amount,hz in ((False,.25,220),(True,.25,440),(True,-.25,110)):
    p=load_plugin(plugin)
    p.voice_mode,p.wave,p.detune="Mono","Sine",0.
    p.amp_sustain,p.noise=1.,1.
    p.mixer_curve="Asymmetric"
    for i in range(1,5):
        setattr(p,f"osc_{i}_level",0.)
    p.attenuator_1_input="DC"
    p.attenuator_1_amount=amount
    p.attenuator_1_audio_out="Noise"
    p.attenuator_2_input_return="Mixer out"
    p.attenuator_2_amount=1.
    p.attenuator_2_destination="Pitch 1"
    p.attenuator_3_input="Osc 1"
    p.attenuator_3_amount=.5
    p.attenuator_3_audio_out="VCA 1"
    p.mixer_dc_coupling=dc
    x=p([(bytes([144,57,100]),0.)],duration=1.,sample_rate=48000,buffer_size=512)
    y=x[0,-24000:]
    peak=np.argmax(abs(np.fft.rfft(y*np.hanning(len(y)),n=96000)))*.5
    print("Mixer return to pitch",dc,amount,peak,"Hz",flush=True)
    assert np.std(y)>.01 and abs(peak-hz)<1 and np.max(abs(x[1,-4800:]))<1.e-4
print("Mixer CV return polarity and VCA isolation PASS")
