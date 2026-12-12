"""Render a four-bar trap drum bus before and after external processing."""
import sys
import numpy as np
from scipy.io import wavfile
from rack_compare import root,rate,compare

def stem(name):
    sr,x=wavfile.read(root/f"atlanta/{name}.wav")
    assert sr==rate and x.dtype==np.int32
    return x[180000:540000].astype(float)/2**31

if sys.argv[1]=="input":
    drums=sum(stem(name) for name in ("Kick","Clap","Hats"))
    (drums*.7/np.max(abs(drums))).astype("<f4").tofile(root/"drums.f32")
else:
    pair=[np.fromfile(root/f"{name}.f32",dtype="<f4").reshape(360000,2)
          for name in ("drums","filtered")]
    for x in pair:
        x[:96]*=np.linspace(0,1,96)[:,None]
        x[-1200:]*=np.linspace(1,0,1200)[:,None]
    pair,measurements=compare(pair)
    for i,(level,peak) in enumerate(measurements):
        print(f"{i*7.5:.1f}s {'Filtered' if i else 'Dry'} {level:.2f} LUFS {peak:.2f} dBTP")
    wavfile.write(root/"External-Drums.wav",rate,np.rint(np.concatenate(pair)*32767).astype("<i2"))
