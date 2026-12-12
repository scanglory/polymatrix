import csv
import numpy as np

with open("build/source.f32","rb") as raw, open("evidence/source.csv","w") as out:
    rows=csv.writer(out,lineterminator="\n")
    rows.writerow(["rate","wave","drive","1x_dBc","2x_dBc","4x_dBc","4x_harmonic_dBc"])
    for rate in (44100,48000,96000):
        signal=np.fromfile(raw,"<f4",40*rate).reshape(4,5,2,rate)
        spectrum=abs(np.fft.rfft(signal*np.hanning(rate)))
        fundamental=np.linalg.norm(spectrum[...,3517:3524],axis=-1)
        for hz in range(0,rate//2+1,3520):
            spectrum[...,max(0,hz-3):hz+4]=0
        leakage=20*np.log10(np.linalg.norm(spectrum,axis=-1)/fundamental)
        assert np.isfinite(leakage).all() and fundamental.min()>50
        for i,wave in enumerate(["saw","square","triangle","sine","pulse"]):
            for j,drive in enumerate([1,7]):
                rows.writerow([rate,wave,drive,*leakage[:,i,j].round(2)])
        # Criteria apply to discontinuous waveforms at this test pitch only.
        idx=[0,1,4]
        assert (leakage[3,idx,0]<-55).all() and (leakage[3,idx,1]<-43).all()
        assert (leakage[3,idx,:]<leakage[0,idx,:]-15).all()
    assert not raw.read()
