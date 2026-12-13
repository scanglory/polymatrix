"""Render two five-key steals, then compare the shared envelope releases."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import phrase, export
from rack_compare import compare, measure, np, rate, root, wavfile

bundle = Path(sys.argv[1]).resolve()
preset = (Path(sys.argv[2]) if len(sys.argv)>2 else
          bundle.parent / "Factory sounds" / "Dusk detuned.vstpreset")
folder = root / "release"
folder.mkdir(exist_ok=True)
notes = [(key, bar+step, bar+8) for bar,chord in
         ((0,(54,61,66,69,73)),(16,(50,57,61,66,69)))
         for key,step in zip(chord,(0,1,2,3,5))]
midi = phrase(folder/"Lift.mid",notes)
parts=[]
for grouped in (False, True):
    p=load_plugin(str(bundle))
    p.load_preset(str(preset.resolve()))
    p.voice_allocation="Reset + recall"
    p.release=1400.
    p.release_chord=grouped
    assert p.voice_mode=="Four notes" and not p.arpeggiator
    x=p(midi,duration=3.75,sample_rate=rate,buffer_size=127).T.astype(float)
    assert np.isfinite(x).all() and .01<np.max(abs(x))<1.
    parts.append(x)
delta=abs(parts[0]-parts[1])
at=int(np.flatnonzero(np.max(delta,axis=1)>1e-6)[0])
print("First change at sample",at,"after release at 45000")
assert 45000<=at<45500 and np.std(delta[47500:66000])>.001
bed=np.zeros_like(parts[0])
for stem in ("Sub","Bell","Air","Kick","Clap","Hats"):
    sr,pcm=wavfile.read(root/"atlanta"/f"{stem}.wav")
    assert sr==rate and pcm.dtype==np.int32
    bed+=pcm[180000:360000].astype(float)/2147483647
gain=.40/max(np.max(abs(x)) for x in parts)
with ZipFile(root/"Bentriarch-Lift.zip","w",ZIP_DEFLATED) as z:
    z.write(preset,preset.name)
    z.write(folder/"Lift.mid","Lift.mid")
    for tag,pair in (("Beat",[bed+gain*x for x in parts]),("Solo",parts)):
        for x in pair:
            x[:96]*=np.linspace(0,1,96)[:,None]
            x[-960:]*=np.linspace(1,0,960)[:,None]
        title="Lift-"+tag
        export(folder,title,("Separate "+tag,"Together "+tag),*compare(pair))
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
    z.writestr("Play.txt","""Lift | Bentriarch 0.44 | 128 BPM
Load Dusk detuned on a fresh instance. Set Flow allocation to Reset + recall,
release to 1400 ms and play Lift.mid once with Mix > Release chord off,
then once with it on. Keep note endings aligned. A fifth key steals the bass
note of each chord. Listen for the tail after the keys lift on beat three.
The second pass starts at 3.75 seconds. Both are software, loudness matched.
The beat adds the same backing. The solo isolates the chord part.
""")
