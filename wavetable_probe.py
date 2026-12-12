"""Compare oscillator magnitudes with Quixotic7 single-cycle tables locally."""
import csv
import hashlib
import io
from pathlib import Path
import warnings
import zipfile
import numpy as np
from scipy.io import wavfile

root = Path("build/wavetable")
archive = root/"reference.zip"
digest = hashlib.sha256(archive.read_bytes()).hexdigest()
assert digest == "d7b0f7473f63d468de2a7f9e008570406cff33ef21af222f470d3c3d4e9df769"
print("Synthstrom Quixotic7 archive SHA256", digest)
x = np.fromfile(root/"probe.f32", dtype=np.float32).reshape(6,48000)
harm = np.arange(1,33)
spec = abs(np.fft.rfft(x))
assert np.all(spec.argmax(axis=1)==220)
amp = spec[:,220*harm]/spec[:,220:221]

def db(v):
    return 20*np.log10(np.maximum(1e-6,v))

with zipfile.ZipFile(archive) as z, open("evidence/oscillator-harmonics.csv","w") as out:
    csvout = csv.writer(out,lineterminator="\n")
    csvout.writerow(["wave","harmonic","table_p05_dBc","table_median_dBc",
                     "table_p95_dBc","engine_dBc","experiment_dBc"])
    for i,name in enumerate(["Saw","Square","Tri","Pulse"]):
        data = z.read("Q7-MoogMatriarchWavetables/Sing-"+name+".wav")
        assert b"<!>2048 " in data[:128]
        with warnings.catch_warnings():
            warnings.simplefilter("ignore",wavfile.WavFileWarning)
            rate, frames = wavfile.read(io.BytesIO(data))
        assert frames.shape==(524288,) and np.isfinite(frames).all()
        frames = frames.reshape(256,2048)
        peaks = abs(np.fft.rfft(frames))[:,1:]
        assert (peaks.argmax(axis=1)==0).all()
        normalized = peaks[:,:32]/peaks[:,0:1]
        ranges = np.percentile(db(normalized),[5,50,95],axis=0)
        median = np.median(normalized,axis=0)
        def error(row):
            return np.linalg.norm(row[1:]-median[1:])*100
        line = f"{name} H2 {ranges[1,1]:.2f} vs engine {db(amp[i,1]):.2f} dBc, H2-32 residual {error(amp[i]):.3f}%"
        candidate = {1:4,3:5}.get(i)
        if candidate:
            ratio = (frames > (frames.min(1)+frames.max(1))[:,None]/2).mean(1)
            width = np.median(np.minimum(ratio,1-ratio))*100
            line += f", short side {width:.3f}%, test residual {error(amp[candidate]):.3f}%"
        print(line)
        for k,h in enumerate(harm):
            csvout.writerow([name,h,*np.round(ranges[:,k],3), round(db(amp[i,k]),3),
                             round(db(amp[candidate,k]),3) if candidate else ""])
