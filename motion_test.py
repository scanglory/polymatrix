import numpy as np
from pathlib import Path
with Path("build/motion.f32").open("rb") as raw:
    print("rate width drive residual_dBc RMS_dBFS peak")
    for rate in (44100,48000,96000):
        for width in (0,.045,.09):
            for drive in (1,7):
                x=np.fromfile(raw,"<f4",rate)
                s=abs(np.fft.rfft(x*np.hanning(rate)))
                level=np.linalg.norm(s[3440:3601])
                for k in range(0,len(s),3520):
                    s[max(0,k-80):k+81]=0
                db=20*np.log10(np.linalg.norm(s)/level)
                print(rate,width,drive,round(db,2),round(10*np.log10(np.mean(x*x)),2),round(max(abs(x)),4))
                assert np.isfinite(db) and db<(-55 if drive==1 else -43)
                if width==0:
                    if drive==1:
                        baseline={}
                    baseline[drive]=np.mean(x*x)
                assert abs(10*np.log10(np.mean(x*x)/baseline[drive]))<.5
    assert not raw.read()
