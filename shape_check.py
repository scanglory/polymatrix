"""Compare normalized harmonic shapes only. Never export reference waveforms."""
import csv
import hashlib
from pathlib import Path
import zipfile
import numpy as np
from compare import load, db

archive=Path.home()/"Library/Caches/PolyMatrix/references/quixotic7.zip"
digest="d7b0f7473f63d468de2a7f9e008570406cff33ef21af222f470d3c3d4e9df769"
if hashlib.sha256(archive.read_bytes()).hexdigest()!=digest:
    raise ValueError("Unexpected source archive")

with zipfile.ZipFile(archive) as bank, open("evidence/shapes.csv","w") as out:
    report=csv.writer(out,lineterminator="\n")
    report.writerow(["wave","harmonic","reference_p10_dBc","median_dBc","p90_dBc","model_dBc"])
    for name,shape in [("Saw","saw"),("Square","square"),("Pulse","pulse"),("Pulse","narrow"),("Tri","triangle")]:
        raw=bank.read(f"Q7-MoogMatriarchWavetables/Sing-{name}.wav")
        assert raw[80:87]==b"<!>2048" and raw[128:132]==b"data"
        frames=np.frombuffer(raw,"<f4",offset=136).reshape(256,2048).astype(float)
        mag=abs(np.fft.rfft(frames))[:,1:17]
        assert np.isfinite(mag).all() and np.all(mag.argmax(axis=1)==0)
        ref=db(mag/mag[:,0,None])
        percentiles=np.percentile(ref,[10,50,90],axis=0)
        rate,x=load(Path(f"build/capture/{shape}-96000.wav"))
        audio=x[rate*5//4:rate*7//4,0]
        model=abs(np.fft.rfft(audio*np.hanning(len(audio))))[110:1761:110]
        predicted=db(model/model[0])
        for n,values in enumerate(percentiles.T):
            report.writerow([shape,n+1,*values.round(2),round(predicted[n],2)])
        duty=((frames>frames.mean(axis=1,keepdims=True)).mean(axis=1))
        print(shape,"positive fraction p10/50/90",np.percentile(duty,[10,50,90]).round(4))
        print("reference",percentiles[1,:8].round(1),"model",predicted[:8].round(1))
