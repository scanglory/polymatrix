"""Separate on-grid chord products from off-grid residual energy."""
from pathlib import Path
import csv
import numpy as np

with Path("build/chords.f32").open("rb") as raw, Path("evidence/chords.csv").open("w") as out:
    writer=csv.writer(out,lineterminator="\n")
    writer.writerow(["rate","lowest_hz","duty","drive","base_residual_db","4x_residual_db","8x_residual_db","4x_improvement_db","4x_peak"])
    for rate in (44100,48000,96000):
        bins=np.arange(rate//2+1)
        for octave in (1,4):
            grid=37*octave
            nearest=(bins+grid//2)%grid-grid//2
            for duty in (.25,.155):
                for drive in (1,7):
                    data=np.fromfile(raw,"<f4",3*rate).reshape(3,rate)
                    assert np.isfinite(data).all()
                    mag=abs(np.fft.rfft(data*np.hanning(rate)))
                    mag[:,:4]=0
                    level=np.linalg.norm(mag[:,abs(nearest)<=3],axis=1)
                    assert level.min()>100
                    residual=20*np.log10(np.linalg.norm(mag[:,abs(nearest)>3],axis=1)/level)
                    assert np.isfinite(residual).all()
                    assert residual[0]-residual[1]>10 and residual[0]-residual[2]>10
                    assert np.max(abs(data))<1
                    writer.writerow([rate,grid*11,duty,drive,*residual.round(2),round(residual[0]-residual[1],2),round(abs(data[1]).max(),4)])
    assert not raw.read()
