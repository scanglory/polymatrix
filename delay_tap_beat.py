"""Play the 128 BPM Steps arpeggiator against two delay clocks."""
from pathlib import Path
import sys
from zipfile import ZIP_DEFLATED, ZipFile
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export, phrase
from rack_compare import compare, measure, np, rate, root, wavfile

plugin = Path(sys.argv[1]).resolve()
bank = Path(sys.argv[2]) if len(sys.argv)>2 else plugin.parent/"Factory sounds"
dest = root/"relay"
dest.mkdir(exist_ok=True)
score = dest/"Relay.mid"
notes = [(n,at,at+length) for at,length,chord in (
    (0,6,(54,61,69)),(10,3,(66,73,81)),(16,6,(50,57,66)),(26,2,(61,66,69)))
    for n in chord]
midi = phrase(score,notes)
patches = []
parts = []
dry = []
for local in (False,True):
    p = load_plugin(str(plugin))
    p.load_preset(str(bank/"Steps.vstpreset"))
    assert p.arpeggiator and p.tapped_tempo==128 and p.delay_source=="Arp / Tap"
    p.delay_tempo=96.
    p.delay_motion=0.
    p.delay=.49
    p.feedback=.34
    p.feedback_path="Ping pong"
    p.independent_delay_tap=local
    file=dest/("Relay 96.vstpreset" if local else "Linked 128.vstpreset")
    file.write_bytes(p.preset_data)
    patches.append(file)
    def play(synth,block):
        y=synth(midi,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
        assert np.isfinite(y).all() and .001<np.max(abs(y))<1
        y[-1200:]*=np.linspace(1,0,1200)[:,None]
        return y
    q=load_plugin(str(plugin))
    q.load_preset(str(file))
    assert q.independent_delay_tap==local and q.delay_tempo==96 and q.tapped_tempo==128
    y=play(p,127)
    assert np.array_equal(y,play(q,512))
    parts.append(y)
    q.delay=0.
    dry.append(play(q,256))
assert np.array_equal(*dry)
diff=abs(parts[1]-parts[0])
first=np.flatnonzero(diff.max(axis=1)>1.e-6)[0]/rate
print("Dry arpeggios and recalled presets identical, first echo difference",first,flush=True)
assert .233<first<.24 and np.std(diff)>.001
bed=np.zeros_like(parts[0])
for name in ("Sub","Air","Kick","Clap","Hats"):
    sr,pcm=wavfile.read(root/"atlanta"/f"{name}.wav")
    assert sr==rate and pcm.dtype==np.int32
    bed+=pcm[180000:360000].astype(float)/2147483647
gain=.35/max(np.max(abs(x)) for x in parts)
mixes=[bed+gain*x for x in parts]
for x in mixes:
    x[:96]*=np.linspace(0,1,96)[:,None]
    x[-960:]*=np.linspace(1,0,960)[:,None]
with ZipFile(root/"Bentriarch-Relay.zip","w",ZIP_DEFLATED) as z:
    for file in (*patches,score):
        z.write(file,file.name)
    for tag,tracks in (("Arp",parts),("Beat",mixes)):
        name="Relay-"+tag
        export(dest,name,("Linked "+tag,"Relay "+tag),*compare(tracks))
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
    z.writestr("Play.txt","""Relay | Bentriarch 0.51 | 128 BPM
Use a fresh instance. Both patches replace the sequence bank.
Load Linked 128 and play Relay.mid. Repeat with Relay 96.
At 3.75 seconds the stereo delay changes to 96 BPM while the arpeggio
stays at 128 BPM. Listen in the gaps between chords. Both patches use
an eighth on the left and a dotted eighth on the right. In Flow, tap
three steady beats to change delay tempo. Choose Arp / Tap to relink.
The two blind players run offline and compare software patches.
""")
