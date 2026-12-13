"""Build and verify one self-contained host recall exercise from the signed bundle."""
from pathlib import Path
import sys
import mido
import numpy as np
from pedalboard import load_plugin
from scipy.io import wavfile
from phrase_compare import phrase
from rack_compare import measure, root, compare

plugin=Path(sys.argv[1]).resolve()
folder=Path(sys.argv[2])
folder.mkdir(parents=True,exist_ok=True)
preset=folder/'Overpass.vstpreset'
score=folder/'Overpass.mid'
reference=folder/'Overpass.wav'
phrase(score,[(key,start+i/8,end) for start,end,chord in [
    (0,5,(42,49,57,61)),(3,4,(73,)),(6,7.5,(49,57,61)),
    (9,14,(45,52,57,64)),(12,13,(76,)),(15,15.75,(61,)),
    (16,21,(38,45,54,61)),(22,23.5,(54,57,61)),(24,27,(40,47,56,59)),
    (28,31,(42,49,57,61))] for i,key in enumerate(chord)])
events=[]
t=0.
for msg in mido.MidiFile(score):
    t+=msg.time
    if not msg.is_meta:
        events.append((bytes(msg.bytes()),t))
def fresh():
    return load_plugin(str(plugin))
def render(p,sr,block):
    audio=p(events,duration=5.,sample_rate=sr,buffer_size=block).T
    assert audio.shape==(5*sr,2) and np.isfinite(audio).all()
    assert .002<np.max(abs(audio))<.95
    assert np.std(audio[4*sr:])>1e-6
    return audio
p=fresh()
p.load_preset(str(plugin.parent/'Factory sounds'/'Glass.vstpreset'))
p.voice_mode,p.voice_allocation='Four notes','Reset + recall'
p.osc_2_range,p.osc_2_waveform='8 ft','Triangle'
p.interstage_saturation,p.organic_drift,p.oscillator_drift=True,True,4.
p.rack_on,p.weight,p.bite,p.motion_fx,p.bloom=True,.24,.32,.42,.38
p.bass_anchor,p.output_trim='160 Hz',5.
p.route_1_input,p.route_1_amount='Aux square',1.
p.parameters['aux_rate'].raw_value=((128/30-.07)/(520-.07))**.2
p.mult_1_socket_1,p.mult_1_jack_2_timing,p.mult_1_jack_3_timing='Route 1','LFO sync','Delay sync'
p.clock,p.left_division,p.delay_spacing='1/4','1/8',0.
p.delay,p.feedback=.28,.27
p.route_2_input,p.route_2_amount='Main LFO',.35
p.mult_2_socket_1,p.mult_2_socket_2,p.mult_2_socket_3='Route 2','CV Cutoff 1','CV Cutoff 2'
preset.write_bytes(p.preset_data)
def reopen():
    q=fresh()
    q.load_preset(str(preset.resolve()))
    return q
for sr in [48000,44100,96000]:
    a=render(p,sr,127)
    q=reopen()
    settings=lambda unit: {k:v.raw_value for k,v in unit.parameters.items()}
    assert settings(p)==settings(q)
    assert np.array_equal(a,render(q,sr,512))
    r=fresh()
    r.raw_state=q.raw_state
    assert np.array_equal(a,render(r,sr,64))
    print(sr,'Hz MIDI, preset and project state exact at 127/512/64 samples',flush=True)
    if sr==48000:
        wavfile.write(reference,sr,a)
        assert np.array_equal(wavfile.read(reference)[1],a)
        print('Reference LUFS and dBTP',measure(a),flush=True)
        for field,off in [('weight',0.),('bite',0.),('motion_fx',0.),('bloom',0.),
                          ('mult_1_socket_1','Off'),('mult_2_socket_1','Off'),
                          ('interstage_saturation',False),('organic_drift',False),
                          ('voice_allocation','Reset')]:
            test=reopen()
            setattr(test,field,off)
            diff=float(np.std(a-render(test,sr,127)))
            print(field,'removed, stereo difference SD',round(diff,7),flush=True)
            assert diff>1.e-5

# Use the same two bars of drums and bass for both passes.
bed=np.zeros((180000,2))
for name in ('Kick','Sub','Air','Clap','Hats'):
    sr,x=wavfile.read(root/'atlanta'/(name+'.wav'))
    assert sr==48000 and x.dtype==np.int32
    bed+=x[180000:360000].astype(float)/2147483647
dry=reopen()
dry.rack_on=False
voices,_=compare([render(unit,48000,127)[:180000].astype(float) for unit in (dry,reopen())])
mixes=[]
for voice in voices:
    mix=bed+.75*voice
    mix[:96]*=np.linspace(0,1,96)[:,None]
    mix[-960:]*=np.linspace(1,0,960)[:,None]
    mixes.append(mix)
mixes,_=compare(mixes)
beat=folder/'Overpass - Beat.wav'
wavfile.write(beat,48000,np.rint(np.concatenate(mixes)*32767).astype('<i2'))
levels=[measure(x.astype(float)/32767) for x in np.split(wavfile.read(beat)[1],2)]
assert abs(levels[0][0]-levels[1][0])<.1 and max(x[1] for x in levels)<-1
print('Rack off then on, matched beat LUFS and dBTP',levels)
