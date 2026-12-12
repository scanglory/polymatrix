"""Evaluate only harmonics below the antialias transition against the same table."""
from pathlib import Path
import numpy as np
import csv

table = list(csv.DictReader(open("evidence/oscillator-harmonics.csv")))
data = np.fromfile("build/sweep.f32",dtype="<f4")
pos = 0
with open("evidence/width-sweep.csv","w") as file:
    writer = csv.writer(file,lineterminator="\n")
    writer.writerow(["sample_rate","hz","wave","harmonics","baseline_error_pct",
                     "offset_error_pct","baseline_spur_dBc","offset_spur_dBc"])
    for rate in (44100,48000,96000):
        for hz in (55,110,220,440,880,1760,3520):
            for shape in ("Square","Pulse"):
                x = data[pos:pos+2*rate].reshape(2,rate)
                pos += 2*rate
                mag = abs(np.fft.rfft(x))
                assert np.all(mag.argmax(axis=1)==hz)
                mag /= mag[:, hz:hz+1]
                n = min(32,int(.44*rate/hz))
                ref = np.array([10**(float(r["table_median_dBc"])/20)
                                for r in table if r["wave"]==shape])[:n]
                errors = np.linalg.norm(mag[:,hz:hz*n+1:hz]-ref,axis=1)*100
                bins = np.arange(mag.shape[1])
                # Exclude two bins around each harmonic for finite tuning error.
                spur = 20*np.log10(mag[:,np.abs((bins+hz//2)%hz-hz//2)>2].max(axis=1))
                writer.writerow([rate,hz,shape,n,*np.round(errors,4),*np.round(spur,2)])
                assert np.isfinite(mag).all()
                assert errors[1] < errors[0], (rate,hz,shape,errors)
assert pos==len(data)
