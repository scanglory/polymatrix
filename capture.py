"""Generate a matching MIDI clip or measure a 10-second untrimmed recording."""
import hashlib
import json
import sys
import wave
from pathlib import Path
import numpy as np
from compare import align, load, measure, db

folder=Path("build/capture")
waves={0:"saw",1:"square",2:"triangle",4:"pulse",5:"narrow"}


def generate():
    folder.mkdir(exist_ok=True)
    # Type 0, 480 ticks per quarter, 120 BPM. 960 ticks per second.
    track=bytes.fromhex("00 ff 51 03 07 a1 20")
    for i in range(3):
        track+=bytes.fromhex("87 40" if i==0 else "8f 00")
        track+=bytes.fromhex("90 39 64 87 40 80 39 00")
    track+=bytes.fromhex("8f 00 ff 2f 00")
    midi=bytes.fromhex("4d546864 00000006 0000 0001 01e0 4d54726b")
    (folder/"three-A3.mid").write_bytes(midi+len(track).to_bytes(4,"big")+track)
    for rate in (44100,48000,96000):
        for key,shape in waves.items():
            x=np.fromfile(f"build/a3_{rate}_{key}.f32","<f4")
            assert len(x)==20*rate and np.max(abs(x))<1
            path=folder/f"{shape}-{rate}.wav"
            with wave.open(str(path),"wb") as out:
                out.setparams((2,3,rate,0,"NONE","NONE"))
                pcm=np.rint(x*8388607).astype("<i4")
                out.writeframes(pcm.view(np.uint8).reshape(-1,4)[:,:3].tobytes())
            report=inspect(path)
            for pulse in report["takes"]:
                assert pulse["fundamental_hz"]==220
                assert abs(pulse["offset_ms"])<5
                assert abs(pulse["gate_ms"]-1000)<5
            print(path,"PASS")


def inspect(path):
    rate,x=load(path)
    if len(x)<rate*9.75 or rate not in (44100,48000,96000):
        raise ValueError("Export from MIDI clip start through 10 s at a supported native rate")
    takes=[]
    for t in (1,4,7):
        window=x[t*rate-rate//4:(t+2)*rate]
        onset,rms,aligned=align(window,rate)
        shift=1000*onset/rate-250
        if abs(shift)>150:
            raise ValueError("Check export start, noise and note timing")
        active=np.max(abs(aligned),axis=1)>.05*np.max(abs(aligned))
        gate=1000*(np.flatnonzero(active)[-1]+1)/rate
        if not 900<gate<1100:
            raise ValueError("Check gate length, release, background noise or tempo")
        takes.append(dict(offset_ms=round(shift,3),gate_ms=round(gate,3),
                          rms_dbfs=round(float(db(rms)),3),**measure(aligned,rate)))
    return dict(rate=rate,sha256=hashlib.sha256(path.read_bytes()).hexdigest(),takes=takes)


if __name__=="__main__":
    if sys.argv[1:]==["--generate"]:
        generate()
    elif len(sys.argv)==3 and sys.argv[2] in waves.values():
        ref=inspect(Path(sys.argv[1]))
        sim=inspect(folder/f"{sys.argv[2]}-{ref['rate']}.wav")
        print(json.dumps(dict(recording=ref,model=sim),indent=2,allow_nan=False))
    else:
        sys.exit("capture.py recording.wav saw|square|triangle|pulse|narrow")
