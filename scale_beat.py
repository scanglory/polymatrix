"""Compare equal temperament with an F# neutral third on the same bell."""
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export, phrase
from rack_compare import compare, measure, np, rate, root, wavfile
import mido

bundle = Path(sys.argv[1]).resolve()
folder = root/"tuning"
archive = root/"Bentriarch-Neutral.zip"


def instrument(path):
    p = load_plugin(str(bundle))
    p.load_preset(str(path.resolve()))
    assert p.tuning_table=="Table 1"
    return p


def probe():
    p = instrument(folder/"Probe.vstpreset")
    for slot, target in [("Table 1", 440*2**(1/24)), ("0  Equal temperament",440)]:
        p.tuning_table = slot
        x = p([(bytes([144,69,100]),0.)],duration=.6,sample_rate=rate,buffer_size=127)[0]
        y = x[4800:].astype(float)
        k = np.flatnonzero((y[:-1]<0)&(y[1:]>=0))
        crossings = k-y[k]/(y[k+1]-y[k])
        hz = (len(k)-1)*rate/(crossings[-1]-crossings[0])
        assert abs(1200*np.log2(hz/target))<1
        print(slot, "saved A4 frequency %.4f Hz PASS"%hz)


def render(path, table, block):
    p = instrument(path/"Neutral.vstpreset")
    p.tuning_table=table
    midi, t = [], 0.
    for msg in mido.MidiFile(path/"Neutral.mid"):
        t += msg.time
        if not msg.is_meta:
            midi.append((bytes(msg.bytes()),t))
    assert len(midi)==24
    x=p(midi,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
    assert np.isfinite(x).all() and .001<np.max(abs(x))<1
    x[-960:] *= np.linspace(1,0,960)[:,None]
    return x


tables = ("0  Equal temperament","Table 1")


def build():
    probe()
    phrase(folder/"Neutral.mid", [(k,t,t+length) for k,t,length in [
        (66,0,2.75),(69,3,2.6),(73,6,.8),(78,7,2),(81,10,1.75),(73,13,1.25),
        (66,16,3),(69,19,1),(73,20,1.6),(76,22,1.5),(81,25,2.75),(69,29,2.6)]])
    pair = [render(folder,t,127) for t in tables]
    for x,t in zip(pair,tables):
        assert np.array_equal(x,render(folder,t,512))
    assert np.array_equal(pair[0][:16875],pair[1][:16875])
    assert np.std(pair[0][18000:26000]-pair[1][18000:26000])>.001
    print("Unchanged F# onset, retuned A and 127/512 sample match PASS")
    bed = np.zeros_like(pair[0])
    for stem in ("Sub","Air","Kick","Clap","Hats"):
        sr,pcm = wavfile.read(root/"atlanta"/f"{stem}.wav")
        assert sr==rate and pcm.dtype==np.int32
        bed += pcm[180000:360000].astype(float)/2147483647
    bed[:96] *= np.linspace(0,1,96)[:,None]
    bed[-960:] *= np.linspace(1,0,960)[:,None]
    gain=.43/max(np.max(abs(x)) for x in pair)
    for name,clips in (("Bells",pair),("Beat",[bed+x*gain for x in pair])):
        export(folder,"Neutral-"+name,("Equal "+name,"Neutral "+name),*compare(clips))
    with ZipFile(archive,"w",ZIP_DEFLATED) as z:
        for ext in ("vstpreset","mid","syx"):
            item=folder/("Neutral."+ext)
            z.write(item,item.name)
        for tag in ("Beat","Bells"):
            for suffix in (".wav","-ABX.html"):
                item=root/("Neutral-"+tag+suffix)
                z.write(item,item.name)
        z.writestr("Play.txt","""Neutral | Bentriarch 0.41 | 128 BPM
The first two bars use equal temperament. At 3.75 seconds the same phrase
repeats with A raised 50 cents in every octave. Over F# this puts the
third halfway between minor and major. All other keys stay in tune.
Open Neutral.vstpreset on a fresh instance. It contains the Glass sound
with the tuning stored in Table 1. Play Neutral.mid. In Mix switch between
0 (equal) and Table 1. To try the tuning on another sound, first save your
project, choose a spare table and use Load .syx to import Neutral.syx.
The WAVs and offline blind tests use software only.
""")


def replay():
    with TemporaryDirectory() as tmp:
        dest=Path(tmp)
        with ZipFile(archive) as z:
            assert z.testzip() is None and len(z.namelist())==8
            assert all(Path(name).name==name for name in z.namelist())
            z.extractall(tmp)
        syx=(dest/"Neutral.syx").read_bytes()
        assert len(syx)==49 and syx[:7]==bytes([240,126,127,8,6,0,1]) and syx[-1]==247
        assert np.bitwise_xor.reduce(np.frombuffer(syx[1:-1],dtype=np.uint8))==0
        assert list(syx[23:-2])==[v for i in range(12) for v in (96 if i==9 else 64,0)]
        for name in ("Beat","Bells"):
            sr,x=wavfile.read(dest/f"Neutral-{name}.wav")
            assert sr==rate and x.shape==(360000,2)
            pair=np.split(x.astype(float)/32767,2)
            assert player([pair])[0]==(dest/f"Neutral-{name}-ABX.html").read_text()
            levels=[measure(x) for x in pair]
            assert abs(levels[0][0]-levels[1][0])<.1 and max(m[1] for m in levels)<-1
            print(name,"PCM16 blind file and loudness PASS",levels)
        for i,t in enumerate(tables):
            x=render(dest,t,256)
            gain=np.sum(x*pair[i])/np.sum(x*x)
            assert gain>0 and np.max(abs(x*gain-pair[i]))<.51/32767
        print("Archive MTS file, MIDI and preset replay at 256 frames within PCM16 rounding PASS")


if __name__=="__main__":
    if "--replay" not in sys.argv:
        build()
    replay()
