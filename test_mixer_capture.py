"""Known transfer fixtures validate analysis, never hardware fidelity."""
from tempfile import TemporaryDirectory
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from mixer_capture import analyze

with TemporaryDirectory() as folder:
    path = Path(folder)/'fixture.wav'
    for rate in (44100,48000,96000):
        t = np.arange(rate*2)/rate
        x = .45*(4*abs((t*220)%1-.5)-1)
        y = np.clip(x*1.6,-.36,.72)
        wavfile.write(path,rate,np.column_stack([x,y]).astype('float32'))
        row=analyze(path)
        assert abs(row[5]-1.6)<.001 and abs(row[6]+.8)<.01 and abs(row[7]-1.6)<.01
        assert row[8]<-1
        for bad in (y*0,y*2,np.roll(y,12),-y,y*t,np.sin(2*np.pi*315*t)*.3):
            wavfile.write(path,rate,np.column_stack([x,bad]).astype('float32'))
            try:
                analyze(path)
            except ValueError:
                continue
            raise AssertionError("invalid capture accepted")
        print(rate,"Hz synthetic slope and extrema, silence, overload, latency, polarity, gain movement and unrelated tone PASS")
