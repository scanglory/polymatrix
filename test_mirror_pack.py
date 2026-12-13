"""Replay the distributed two-channel MIDI and compare both listening files."""
from pathlib import Path
from tempfile import TemporaryDirectory
import sys
from zipfile import ZipFile
import mido
import numpy as np
from pedalboard import load_plugin
from blind_test import player
from rack_compare import measure, wavfile

plugin=str(Path(sys.argv[1]).resolve())
with TemporaryDirectory() as work:
    folder=Path(work)
    with ZipFile("build/Bentriarch-Mirror.zip") as z:
        assert z.testzip() is None and len(z.namelist())==10
        assert all(Path(name).name==name for name in z.namelist())
        z.extractall(folder)
    def read(name):
        t=0.
        for m in mido.MidiFile(folder/(name+".mid")):
            t+=m.time
            if not m.is_meta:
                yield bytes(m.bytes()),t
    midi=list(read("Split"))
    assert {msg[0]&15 for msg,t in midi}=={0,1}
    for title in ("Keys","Beat"):
        rate,pcm=wavfile.read(folder/f"Mirror-{title}.wav")
        assert rate==48000 and pcm.shape==(360000,2)
        tracks=np.split(pcm.astype(float)/32767,2)
        assert (folder/f"Mirror-{title}-ABX.html").read_text()==player([tracks])[0]
        levels=[measure(a) for a in tracks]
        assert abs(levels[0][0]-levels[1][0])<.1 and max(t for _,t in levels)<-1
        print(title,"packed ABX audio matches comparison WAV",levels)
        if title=="Keys":
            keys=tracks
    for channel,name,part in [(1,"Afterglow","Keys"),(2,"After Hours 808","Bass")]:
        for i,mode in enumerate(("Separate","Follow active") if channel==1 else ("Separate",)):
            p=load_plugin(plugin)
            p.load_preset(str(folder/(name+".vstpreset")))
            p.midi_input_channel=str(channel)
            if channel==1:
                p.route_1_input="Key gate"
                p.route_2_input="Key pitch"
                p.cv_mirroring=mode
            x=p(midi,duration=3.75,sample_rate=rate,buffer_size=256).T.astype(float)
            p.midi_input_channel="All"
            y=p(list(read(part)),duration=3.75,sample_rate=rate,buffer_size=256).T
            assert np.std(x)>.001 and np.array_equal(x,y)
            if channel==1:
                x[:96]*=np.linspace(0,1,96)[:,None]
                x[-960:]*=np.linspace(1,0,960)[:,None]
                gain=np.sum(keys[i]*x)/np.sum(x*x)
                assert gain>0 and np.max(abs(gain*x-keys[i]))<.51/32767
    print("Packed presets and MIDI match isolated parts at 256 frames. Both keys clips match within PCM16 rounding PASS")
