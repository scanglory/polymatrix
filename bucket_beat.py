"""Compare ordinary and clocked delay with level-matched trap bells."""
from pathlib import Path
import sys
from zipfile import ZIP_DEFLATED, ZipFile
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export, phrase
from rack_compare import compare, measure, np, rate, root, wavfile

plugin = Path(sys.argv[1]).resolve()
bank = Path(sys.argv[2]) if len(sys.argv)>2 else plugin.parent/"Factory sounds"
dest = root/"patina"
dest.mkdir(exist_ok=True)
score = dest/"Patina.mid"
midi = phrase(score, [(66,0,2),(73,3,4),(81,6,7),(78,10,11),
                      (66,16,18),(73,20,21),(81,22,23),(76,25,26)])
patches = []
parts = []
dry = []
for local in (False,True):
    p = load_plugin(str(plugin))
    p.load_preset(str(bank/"Glass dark echo.vstpreset"))
    p.delay_circuit="Bright"
    p.delay_motion=0.
    p.delay=.55
    p.feedback=.37
    p.bucket_delay="BBD bright" if local else "Off"
    file=dest/("Patina.vstpreset" if local else "Bright.vstpreset")
    file.write_bytes(p.preset_data)
    patches.append(file)
    def play(synth,block):
        y=synth(midi,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
        assert np.isfinite(y).all() and .001<np.max(abs(y))<1
        y[-1200:]*=np.linspace(1,0,1200)[:,None]
        return y
    q=load_plugin(str(plugin))
    q.load_preset(str(file))
    assert q.bucket_delay==p.bucket_delay and q.delay_circuit=="Bright"
    y=play(p,127)
    assert np.array_equal(y,play(q,512))
    parts.append(y)
    q.delay=0.
    dry.append(play(q,256))
assert np.array_equal(*dry)
diff=abs(parts[1]-parts[0])
first=np.flatnonzero(diff.max(axis=1)>1.e-6)[0]/rate
print("Dry bells and recalled presets identical, first echo difference",first,flush=True)
assert .233<first<.24 and np.std(diff)>.001
bed=np.zeros_like(parts[0])
for name in ("Sub","Air","Chords","Kick","Clap","Hats"):
    sr,pcm=wavfile.read(root/"atlanta"/f"{name}.wav")
    assert sr==rate and pcm.dtype==np.int32
    bed+=pcm[180000:360000].astype(float)/2147483647
gain=.35/max(np.max(abs(x)) for x in parts)
mixes=[bed+gain*x for x in parts]
for x in mixes:
    x[:96]*=np.linspace(0,1,96)[:,None]
    x[-960:]*=np.linspace(1,0,960)[:,None]
with ZipFile(root/"Bentriarch-Patina.zip","w",ZIP_DEFLATED) as z:
    for file in (*patches,score):
        z.write(file,file.name)
    for tag,tracks in (("Bells",parts),("Beat",mixes)):
        name="Patina-"+tag
        export(dest,name,("Bright "+tag,"Patina "+tag),*compare(tracks))
        audio=root/(name+".wav")
        page=root/(name+"-ABX.html")
        sr,pcm=wavfile.read(audio)
        assert sr==rate and pcm.shape==(360000,2)
        clips=np.split(pcm.astype(float)/32767,2)
        assert player([clips])[0]==page.read_text()
        levels=[measure(x) for x in clips]
        assert abs(levels[0][0]-levels[1][0])<.1 and max(v[1] for v in levels)<-1
        print(tag,"blind player and loudness PASS",levels)
        for file in (audio,page):
            z.write(file,file.name)
    z.writestr("Play.txt","""Patina | Bentriarch 0.52 | 128 BPM
Open a fresh instance. Both patches replace the sequence bank.
Play Patina.mid with Bright, then Patina. Only the Bucket delay override changes.
At 3.75 seconds BBD bright replaces Bright. Listen to the high notes in
the stereo repeats. Both use ping pong, left eighth and right dotted eighth.
Try BBD dark in Flow for a softer response. The two offline blind tests use
software only. The original stereo backing remains identical.
""")
