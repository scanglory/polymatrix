"""Verify the zipped preset, MIDI, ABX pair and exported stems."""
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile

from pedalboard import load_plugin
import mido
import numpy as np
from scipy.io import wavfile
from rack_compare import measure
from blind_test import player

with TemporaryDirectory() as work:
    folder=Path(work)
    with ZipFile("build/Bentriarch-Resume.zip") as z:
        assert z.testzip() is None and len(z.namelist())==11
        assert all(Path(name).name==name for name in z.namelist())
        z.extractall(folder)
    events=[]
    t=0.
    for m in mido.MidiFile(folder/"Triggers.mid"):
        t+=m.time
        if not m.is_meta:
            events.append((bytes(m.bytes()),t))
    assert len(events)==10
    for tag,type_ in (("Solo","solo"),("Beat","mix")):
        sr,clip=wavfile.read(folder/f"Resume-{tag}.wav")
        assert sr==48000 and clip.shape==(360000,2)
        html=(folder/f"Resume-{tag}-ABX.html").read_text()
        assert html==player([np.split(clip.astype(float)/32767.,2)])[0]
        loud=[]
        for i,mode in enumerate(("Restart","Resume")):
            rate,track=wavfile.read(folder/f"{mode} {type_}.wav")
            assert rate==sr and track.shape==(180000,2)
            loud.append(measure(track)[0])
            pcm=clip[i*180000:(i+1)*180000]/32767.
            assert np.max(np.abs(track-pcm))<.51/32767
            if tag=="Solo":
                p=load_plugin(str(Path(sys.argv[1]).resolve()))
                p.load_preset(str(folder/"Underpass.vstpreset"))
                p.sequence_keyboard="First note"
                p.resume_sequence=bool(i)
                x=p(events,duration=3.75,sample_rate=rate,buffer_size=256).T.astype(float)
                x[-960:]*=np.linspace(1,0,960)[:,None]
                gain=np.sum(x*track)/np.sum(x*x)
                assert gain>0 and np.max(abs(track-gain*x))<1.e-6
        assert abs(loud[0]-loud[1])<.1
        print(tag,"archive audio and level checks PASS",loud)
    print("Packed preset and MIDI rendered at 256 frames, both solo stems matched PASS")
