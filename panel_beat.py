"""Replay real CC16/48 captures against one unchanged two-bar Glass score."""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
import sys
import mido
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export
from rack_compare import compare, measure, np, rate, root, wavfile

plugin = Path(sys.argv[1]).resolve()
dest = root/"panel"
archive = root/"Bentriarch-Fine.zip"


def write_midi(bits):
    rows = np.loadtxt(root/f"Panel-{bits}.csv", delimiter=",", dtype=int, ndmin=2)
    assert rows.tolist()==([[16,64]] if bits==7 else [[16,64],[48,6]])
    midi = mido.MidiFile(ticks_per_beat=480)
    track = midi.add_track()
    track.append(mido.MetaMessage("set_tempo", tempo=mido.bpm2tempo(128)))
    for cc,val in rows.tolist():
        track.append(mido.Message("control_change",channel=8,control=cc,value=val))
    last = 0
    for key,start,duration in [(66,0,3),(73,4,1),(81,6,3),(78,10,2),(69,13,2),
                               (66,16,3),(73,20,1),(81,22,3),(76,26,1),(73,28,3)]:
        track.append(mido.Message("note_on",note=key,velocity=100,channel=8,time=start*120-last))
        track.append(mido.Message("note_off",note=key,velocity=0,channel=8,time=duration*120))
        last = (start+duration)*120
    track.append(mido.MetaMessage("end_of_track",time=3840-last))
    midi.save(dest/f"Fine-{bits}.mid")


def render(folder,bits,block,manual=False):
    p=load_plugin(str(plugin))
    p.load_preset(str((folder/"Glass.vstpreset").resolve()))
    assert p.panel_cc_input=="Read off" and p.panel_cc_output=="Send off"
    expected = 9 if bits==7 else 1
    if manual:
        p.parameters["osc_2_tune"].raw_value=(1200+expected)/2400
    else:
        p.panel_cc_input=f"Read {bits} bit"
    midi,t=[],0.
    for msg in mido.MidiFile(folder/f"Fine-{bits}.mid"):
        t+=msg.time
        if not msg.is_meta and not (manual and msg.type=="control_change"):
            midi.append((bytes(msg.bytes()),t))
    assert round(t*rate)==180000
    x=p(midi,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
    assert p.osc_2_tune==expected, p.osc_2_tune
    assert np.isfinite(x).all() and .001<np.max(abs(x))<1
    x[-960:] *= np.linspace(1,0,960)[:,None]
    return x


def build():
    dest.mkdir(exist_ok=True)
    (dest/"Glass.vstpreset").write_bytes((plugin.parent/"Factory sounds"/"Glass.vstpreset").read_bytes())
    bells=[]
    for bits in (7,14):
        write_midi(bits)
        x=render(dest,bits,127)
        assert np.array_equal(x,render(dest,bits,512,True))
        bells.append(x)
        print(bits,"bit received","9 cents." if bits==7 else "1 cent.","Captured CC matches direct dial setting PASS")
    bed=np.zeros_like(bells[0])
    for stem in ("Sub","Air","Kick","Clap","Hats"):
        sr,pcm=wavfile.read(root/"atlanta"/f"{stem}.wav")
        assert sr==rate and pcm.dtype==np.int32
        bed+=pcm[180000:360000].astype(float)/2147483647
    bed[:96]*=np.linspace(0,1,96)[:,None]
    bed[-960:]*=np.linspace(1,0,960)[:,None]
    gain=.43/max(np.max(abs(x)) for x in bells)
    for tag,pair in (("Bells",bells),("Beat",[bed+gain*x for x in bells])):
        export(dest,"Fine-"+tag,("7 bit "+tag,"14 bit "+tag),*compare(pair))
    with ZipFile(archive,"w",ZIP_DEFLATED) as z:
        for name in ("Glass.vstpreset","Fine-7.mid","Fine-14.mid"):
            z.write(dest/name,name)
        for tag in ("Beat","Bells"):
            for suffix in (".wav","-ABX.html"):
                item=root/("Fine-"+tag+suffix)
                z.write(item,item.name)
        z.writestr("Play.txt","""Fine | Bentriarch 0.42 | 128 BPM
The same Glass bell phrase plays twice. At 3.75 seconds the CC resolution
switches from 7 to 14 bits. The source set Osc 2 tune to +1 cent. With
the full two-octave dial span the coarse message recalls +9 cents and
the fine pair recalls +1. A cent is one hundredth of a semitone.
Load Glass.vstpreset on a fresh instance and use MIDI input All or 9.
In I/O set Panel CC to Read 7 bit for Fine-7.mid or Read 14 bit for
Fine-14.mid. Start at the beginning, including the controllers on beat 1.
Your host must pass the CC messages on channel 9. If it filters them,
set the receiver knob directly. The HTML files run blind tests offline.
All sounds are software. This tests MIDI precision, not hardware tone.
""")


def replay():
    with TemporaryDirectory() as tmp:
        folder=Path(tmp)
        with ZipFile(archive) as z:
            assert z.testzip() is None and len(z.namelist())==8
            assert all(Path(n).name==n for n in z.namelist())
            z.extractall(tmp)
        for tag in ("Beat","Bells"):
            sr,x=wavfile.read(folder/f"Fine-{tag}.wav")
            assert sr==rate and x.shape==(360000,2)
            pair=np.split(x.astype(float)/32767,2)
            assert player([pair])[0]==(folder/f"Fine-{tag}-ABX.html").read_text()
            levels=[measure(a) for a in pair]
            assert abs(levels[0][0]-levels[1][0])<.1 and max(m[1] for m in levels)<-1
            print(tag,"PCM16 blind file and loudness PASS",levels)
        for i,bits in enumerate((7,14)):
            x=render(folder,bits,256)
            gain=np.sum(x*pair[i])/np.sum(x*x)
            assert gain>0 and np.max(abs(gain*x-pair[i]))<.51/32767
        print("Archive preset and CC MIDI replay at 256 frames within PCM16 rounding PASS")


if __name__=="__main__":
    if "--replay" not in sys.argv:
        build()
    replay()
