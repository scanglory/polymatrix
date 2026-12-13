"""Software-only end-to-end controls for the hardware reference workflow."""
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
from reference_abx import build, prepare, write24, load

plugin=Path(sys.argv[1]).resolve()
references=Path("build/capture")
with TemporaryDirectory() as tmp:
    root=Path(tmp)
    for sr in (44100,48000,96000):
        for shape,file in (("Saw","saw"),("Square","square"),("Triangle","triangle"),("Pulse","narrow")):
            folder=root/f"{shape}-{sr}"
            report=build(references/f"{file}-{sr}.wav",plugin,shape,folder,"software")
            assert report["source_declaration"]=="software"
            assert (folder/"listen.html").read_text().count(report["audioID"])==1
            for side in ("reference","plugin"):
                takes=report[side]["takes"]
                assert len(takes)==3 and all(t["fundamental_hz"]==220 for t in takes)
            a,b=np.array(report["playback_lufs_dbtp"])
            delta=abs(a[:,0]-b[:,0]).max()
            assert delta<=.2
            print(sr,shape,"three notes, largest LU difference",round(delta,3),report["audioID"],"PASS",flush=True)
    sr,x=load(references/"saw-48000.wav")
    for case in ("missing", "gain", "timing", "one channel", "wrong pitch"):
        data=x.copy()
        if case=="missing":
            data[3*sr:6*sr]=0
        if case=="gain":
            data[3*sr:6*sr]*=.5
        if case=="timing":
            data[3*sr:6*sr]=np.roll(data[3*sr:6*sr],sr//20,axis=0)
        if case=="one channel":
            data[3*sr:6*sr,1]=0
        if case=="wrong pitch":
            t=np.arange(sr)/sr
            data[4*sr:5*sr]=.1*np.sin(2*np.pi*247*t)[:,None]
        file=root/"bad.wav"
        write24(file,data,sr)
        try:
            prepare(file)
        except ValueError:
            print("Rejected",case,"PASS")
        else:
            raise AssertionError(case)
