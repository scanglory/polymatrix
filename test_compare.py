from compare import compare, load
from pathlib import Path
from tempfile import TemporaryDirectory
import numpy as np
import wave

with TemporaryDirectory() as folder:
    capture=Path(folder)/"synthetic.wav"
    for rate in (44100,48000,96000):
        candidate=Path(f"evidence/{rate}_saw.wav")
        _,x=load(candidate)
        with wave.open(str(capture),"wb") as f:
            f.setparams((2,3,rate,0,"NONE","NONE"))
            scaled=(x*2**22).astype("<i4")
            f.writeframes(bytes(6*1234)+scaled.view(np.uint8).reshape(-1,4)[:,:3].tobytes())
        result=compare(capture,candidate)
        first,second=result["onsets_frames"]
        assert first-second==1234
        assert result["candidate_gain_db"]==-6.0206
        assert result["reference"]==result["candidate"]
        assert result["candidate"]["fundamental_hz"]==220
        print(rate,"PASS 24-bit synthetic reference, 1234 frames offset, -6.0206 dB, A3")
