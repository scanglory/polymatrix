"""Compare the previous initial allocation with the new Reset default."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import phrase, export
from rack_compare import compare, measure, np, rate, root, wavfile

bundle = Path(sys.argv[1]).resolve()
folder = root / "rotation"
folder.mkdir(exist_ok=True)
notes = [(key,bar+start,bar+end)
         for bar,chord in ((0,(54,61,66,69,73)),(16,(50,57,61,66,69)))
         for key,start,end in zip(chord,(0,2,3,5,7),(12,11,12,12,10))]
midi = phrase(folder/"Rotation.mid",notes)
parts=[]
presets=[]
for policy in ("Stack all","Reset"):
    p=load_plugin(str(bundle))
    assert p.voice_allocation=="Reset" and p.voice_mode=="Four notes"
    if policy=="Stack all":
        p.voice_allocation=policy
    p.cutoff=1250.
    p.resonance=.24
    p.attack=24.
    p.release=360.
    p.amp_sustain=.64
    p.osc_2_waveform="Triangle"
    p.osc_3_waveform="Square"
    p.osc_4_waveform="Sine"
    path=folder/(policy+".vstpreset")
    path.write_bytes(p.preset_data)
    presets.append(path)
    def play(synth,block):
        return synth(midi,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
    x=play(p,127)
    q=load_plugin(str(bundle))
    q.load_preset(str(path))
    assert q.voice_allocation==policy and np.array_equal(x,play(q,512))
    assert np.isfinite(x).all() and .001<np.max(abs(x))<1.
    parts.append(x)
assert np.std(parts[0]-parts[1])>.001
print("Stack all and Reset preset recall and 127/512 block replay PASS")
bed=np.zeros_like(parts[0])
for stem in ("Sub","Bell","Air","Kick","Clap","Hats"):
    sr,pcm=wavfile.read(root/"atlanta"/f"{stem}.wav")
    assert sr==rate and pcm.dtype==np.int32
    bed+=pcm[180000:360000].astype(float)/2147483647
gain=.40/max(np.max(abs(x)) for x in parts)
with ZipFile(root/"Bentriarch-Rotation.zip","w",ZIP_DEFLATED) as z:
    for preset in presets:
        z.write(preset,preset.name)
    z.write(folder/"Rotation.mid","Rotation.mid")
    for tag,pair in (("Beat",[bed+gain*x for x in parts]),("Solo",parts)):
        for x in pair:
            x[:96]*=np.linspace(0,1,96)[:,None]
            x[-960:]*=np.linspace(1,0,960)[:,None]
        title="Rotation-"+tag
        export(folder,title,("Stack all "+tag,"Reset "+tag),*compare(pair))
        wav=root/(title+".wav")
        page=root/(title+"-ABX.html")
        sr,pcm=wavfile.read(wav)
        assert sr==rate and pcm.shape==(360000,2)
        clips=np.split(pcm.astype(float)/32767,2)
        assert player([clips])[0]==page.read_text()
        metrics=[measure(x) for x in clips]
        assert abs(metrics[0][0]-metrics[1][0])<.1 and max(m[1] for m in metrics)<-1
        print(tag,"blind audio and PCM16 loudness PASS",metrics)
        for asset in (wav,page):
            z.write(asset,asset.name)
    z.writestr("Play.txt","""Rotation | Bentriarch 0.48 | 128 BPM
Load Stack all into a fresh instance and play Rotation.mid. Repeat with Reset.
The presets replace the sequence bank. Only Flow allocation differs.
Both bars build up a chord. The fifth note takes the oldest pitch in Reset.
Listen for the individual waveforms entering one at a time at 3.75 seconds.
The offline comparison pages play two software patches at matched loudness.
""")
