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
    with ZipFile("build/Bentriarch-Relay.zip") as z:
        assert z.testzip() is None and len(z.namelist())==11
        assert all(Path(name).name==name for name in z.namelist())
        z.extractall(folder)
    events=[]
    seconds=0.
    for msg in mido.MidiFile(folder/"Underpass.mid"):
        seconds+=msg.time
        if not msg.is_meta:
            events.append((bytes(msg.bytes()),seconds))
    assert len(events)==16 and round(seconds*48000)==180000
    for title in ("Beat","Bass"):
        sr,x=wavfile.read(folder/f"Relay-{title}.wav")
        assert sr==48000 and x.shape==(360000,2)
        pair=np.split(x.astype(float)/32767,2)
        html,_=player([pair])
        assert html==(folder/f"Relay-{title}-ABX.html").read_text()
        levels=[measure(a) for a in pair]
        assert abs(levels[0][0]-levels[1][0])<.1 and max(m[1] for m in levels)<-1
        print(title,"PCM16 blind file and level match PASS",levels)
    for i,name in enumerate(("Weight 808","Wide Body 808")):
        p=load_plugin(str(Path(sys.argv[1]).resolve()))
        p.load_preset(str(folder/(name+".vstpreset")))
        assert not p.send_keys and not p.send_arp_seq
        y=p(events,duration=3.75,sample_rate=sr,buffer_size=256).T.astype(float)
        y[-960:]*=np.linspace(1,0,960)[:,None]
        gain=np.sum(y*pair[i])/np.sum(y*y)
        assert gain>0 and np.max(abs(gain*y-pair[i]))<.51/32767
    print("Captured MIDI and both 808 presets replay at 256 frames within PCM16 rounding PASS")
    for name,steps,seconds in (("Underpass",8,3.75),("Afterglow",17,1.875)):
        p=load_plugin(str(Path(sys.argv[1]).resolve()))
        p.load_preset(str(folder/(name+".vstpreset")))
        assert p.arpeggiator and p.sequence_keyboard=="Independent"
        assert p.pattern_cv_only==(name=="Afterglow")
        seq=mido.MidiFile(folder/(name+".mid"))
        assert round(seq.length*48000)==seconds*48000
        assert sum(m.time for m in seq.tracks[0])==seconds*48000
        assert sum(m.type=="note_on" for m in seq)==steps
    print("Source presets, captured note counts and loop lengths PASS")
