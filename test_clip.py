"""Decode the generated fixed-format MIDI track and check wall-clock gates."""
from pathlib import Path
from io import BytesIO

data=Path("build/capture/three-A3.mid").read_bytes()
assert data[:4]==b"MThd" and data[14:18]==b"MTrk"
assert int.from_bytes(data[18:22],"big")==len(data)-22
ppq=int.from_bytes(data[12:14],"big")
track=BytesIO(data[22:])
gates=[]
time=0
while True:
    delta=0
    while True:
        byte=track.read(1)[0]
        delta=(delta<<7)+(byte&127)
        if byte<128:
            break
    status,key,value=track.read(3)
    if (status,key,value)==(255,81,3):
        tempo=int.from_bytes(track.read(3),"big")
        assert delta==0
        continue
    time+=delta*tempo/(ppq*1e6)
    if (status,key,value)==(255,47,0):
        break
    assert key==57 and (status,value) in [(144,100),(128,0)]
    gates.append((time,status))
assert gates==[(1,144),(2,128),(4,144),(5,128),(7,144),(8,128)]
assert time==10 and not track.read()
print("PASS MIDI 57 on 1/4/7 s, off 2/5/8 s, end 10 s")
