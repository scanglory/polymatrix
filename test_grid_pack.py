"""Verify packaged MIDI timing and both blind listening comparisons."""
from pathlib import Path
from tempfile import TemporaryDirectory
import sys
from zipfile import ZipFile
import mido
from pedalboard import load_plugin
from blind_test import player
from rack_compare import measure, wavfile, np

with TemporaryDirectory() as work:
    folder=Path(work)
    with ZipFile("build/Bentriarch-Grid.zip") as z:
        assert z.testzip() is None and len(z.namelist())==7
        assert all(Path(name).name==name for name in z.namelist())
        z.extractall(folder)
    events=[]
    seconds=0.
    for msg in mido.MidiFile(folder/"Early.mid"):
        seconds+=msg.time
        if not msg.is_meta:
            events.append((bytes(msg.bytes()),seconds))
    assert len(events)==32
    for title in ("Beat","Arp"):
        sr,x=wavfile.read(folder/f"Grid-{title}.wav")
        assert sr==48000 and x.shape==(360000,2)
        pair=np.split(x.astype(float)/32767,2)
        html,_=player([pair])
        assert html==(folder/f"Grid-{title}-ABX.html").read_text()
        levels=[measure(a) for a in pair]
        assert abs(levels[0][0]-levels[1][0])<.1 and max(m[1] for m in levels)<-1
        print(title,"PCM16 blind file and level match PASS",levels)
    for i,locked in enumerate((False,True)):
        p=load_plugin(str(Path(sys.argv[1]).resolve()))
        p.load_preset(str(folder/"Steps.vstpreset"))
        assert p.clock_output_pulses=="4 PPQN" and not p.always_send_clock
        assert not p.lock_keys_to_grid and p.tapped_tempo==128 and p.division=="1/16"
        p.swing=50.
        p.lock_keys_to_grid=locked
        y=p(events,duration=3.75,sample_rate=sr,buffer_size=256).T.astype(float)
        y[:96]*=np.linspace(0,1,96)[:,None]
        y[-960:]*=np.linspace(1,0,960)[:,None]
        gain=np.sum(y*pair[i])/np.sum(y*y)
        assert gain>0 and np.max(abs(gain*y-pair[i]))<.51/32767
    print("Steps preset and early MIDI matched both arpeggios at 256 frames within PCM16 rounding PASS")
