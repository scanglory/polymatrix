"""Compare two timing settings with the same held chords at 128 BPM."""
from pathlib import Path
import sys
from zipfile import ZIP_DEFLATED, ZipFile
from pedalboard import load_plugin
from phrase_compare import export, phrase
from blind_test import player
from rack_compare import compare, measure, np, rate, root, wavfile

plugin=str(Path(sys.argv[1]).resolve())
dest=root/"staircase"
dest.mkdir(exist_ok=True)
score=dest/"Staircase.mid"
notes=phrase(score,[(key,start,start+15.75) for start,chord in
                    [(0,(54,61,66,69)),(16,(54,61,67,69))] for key in chord])
parts=[]
with ZipFile(root/"Bentriarch-Staircase.zip","w",ZIP_DEFLATED) as archive:
    archive.write(score,score.name)
    for label,swing in (("Straight",50),("Swing",66)):
        p=load_plugin(plugin)
        p.load_preset(str((root/"atlanta"/"Dusk.vstpreset").resolve()))
        p.attack,p.release,p.delay,p.feedback=12.,95.,.12,.21
        p.parameters["tapped_tempo"].raw_value=128/300
        p.wave,p.cutoff,p.resonance="Saw",990.,.32
        p.main_shape,p.main_rate,p.swing="Staircase",3.2,swing
        p.pitch_amount,p.cutoff_amount,p.wheel_floor=0.,3.75,1.
        p.division,p.arpeggiator="1/16",False
        assert p.swing==swing and p.tapped_tempo==128
        preset=dest/(label+".vstpreset")
        preset.write_bytes(p.preset_data)
        archive.write(preset,preset.name)
        q=load_plugin(plugin)
        q.load_preset(str(preset.resolve()))
        x=p(notes,duration=3.75,sample_rate=rate,buffer_size=127).T
        assert np.array_equal(x,q(notes,duration=3.75,sample_rate=rate,buffer_size=512).T)
        assert .001<np.std(x) and abs(x).max()<1
        parts.append(x.astype(float))
    first=np.flatnonzero(np.any(parts[0]!=parts[1],axis=1))
    assert len(first) and 5625<=first[0]<=5628,first[:5]
    print("First difference at sample",first[0],"of the first offbeat at 128 BPM")
    bed=np.zeros_like(parts[0])
    for name in ("Sub","Bell","Air","Kick","Clap","Hats"):
        sr,pcm=wavfile.read(root/"atlanta"/f"{name}.wav")
        assert sr==rate and pcm.dtype==np.int32
        bed+=pcm[180000:360000].astype(float)/2147483647
    for x in [*parts,bed]:
        x[:96]*=np.linspace(0,1,96)[:,None]
        x[-960:]*=np.linspace(1,0,960)[:,None]
    balanced,metrics=compare(parts)
    gain=.42/max(abs(x).max() for x in balanced)
    for tag,mix in (("Keys",(balanced,metrics)),("Beat",compare([bed+gain*x for x in balanced]))):
        title="Staircase-"+tag
        export(dest,title,("Straight "+tag,"Swing "+tag),*mix)
        audio=root/(title+".wav")
        page=root/(title+"-ABX.html")
        sr,x=wavfile.read(audio)
        assert sr==rate and x.shape==(360000,2)
        clips=np.split(x.astype(float)/32767.,2)
        assert player([clips])[0]==page.read_text()
        values=[measure(c) for c in clips]
        assert abs(values[0][0]-values[1][0])<.1 and max(v[1] for v in values)<-1
        print(tag,"PCM loudness, peak, preset recall and blind player PASS",values)
        for asset in (audio,page):
            archive.write(asset,asset.name)
    archive.writestr("Play.txt","""Staircase | 128 BPM | Bentriarch 0.64
Load either preset in a fresh instance. Play Staircase.mid from the start.
The two held chords repeat at 3.75 seconds. Straight uses 50% swing and
Swing uses 66%. Listen for the delayed filter accents between beats.
The arp is off. The main triangle is sampled at the sixteenth-note clock
and held to the next clock edge. Wheel floor is full so the effect is audible.
Keys isolates the synth. Beat adds the same six Atlanta stems in each pass.
Both blind tests compare software settings. No hardware audio is included.
""")
