import csv, wave
from pathlib import Path
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

p = Path("evidence")
def db(x):
    return 20*np.log10(np.maximum(x, 1e-12))

fig, axes = plt.subplots(2, 2, figsize=(11,7), layout="constrained")
rows = list(csv.DictReader((p/"bench.csv").open()))
assert len(rows)==27
for row in rows:
    rate = int(row["rate"])
    tone, impulse = np.fromfile(p/(row["id"]+".f32"), "<f4").reshape(2,rate)
    mag = abs(np.fft.rfft(tone))
    residual = mag.copy()
    residual[::7013] = 0
    alias = db(np.linalg.norm(residual)/mag[7013])
    row["residual_dBc"] = round(alias,2)
    row["one_core_pct"] = round(float(row["ns_per_sample"])*rate*1e-7,3)
    assert np.isfinite(alias) and np.isfinite(impulse).all()
    if rate==48000 and row["os"]=="4":
        axes[0,0].semilogx(range(1,20001), db(abs(np.fft.rfft(impulse))[1:20001]*1000),label="Model "+row["model"])
        axes[0,1].plot(db(mag/mag[7013]),alpha=.72)
with (p/"results.csv").open("w") as out:
    w=csv.DictWriter(out,lineterminator="\n",fieldnames=list(rows[0]))
    w.writeheader()
    w.writerows(rows)
def read(name):
    with wave.open(str(p/("48000_"+name+".wav"))) as f:
        return np.frombuffer(f.readframes(96000),"<i2").reshape(-1,2)/32768.
for name in ["sine","saw","drive"]:
    a=read(name)[24000:48000,0]
    spec=abs(np.fft.rfft(a*np.hanning(len(a))))
    axes[1,0].plot(np.arange(1,17), db(spec[110:1761:110]/spec[110]),"o-",label=name)
for name in ["envelope","delay"]:
    a=read(name)
    rms=np.sqrt(np.mean(a.reshape(-1,240,2)**2,axis=1))
    axes[1,1].plot(np.arange(400)*.005,db(rms[:,0]),label=name+" L")
    print(name,"L/R correlation",round(np.corrcoef(a.T)[0,1],4),"peak RMS bin ms",5*rms[:,0].argmax(),"RMS dBFS at 10/200/1100ms",db(rms[[2,40,220],0]))
for ax,title,x,y in zip(axes.flat,["Small-signal response","Driven tone at 7013 Hz","Harmonics relative to 220 Hz","5 ms RMS"],["Hz","Hz","Harmonic","Seconds"],["Gain (dB)","dBc","dBc","dBFS"]):
    ax.set(title=title,xlabel=x,ylabel=y)
    ax.grid(alpha=.25)
    if ax!=axes[0,1]: ax.legend()
axes[0,1].set_ylim(-115,5)
axes[1,1].set_ylim(-85,0)
fig.suptitle("PolyMatrix   /   48 kHz   ·   4× ladder oversampling   ·   synthetic tests")
fig.savefig(p/"report.png",dpi=140)
for row in rows:
    if row["os"]=="4":
        assert row["residual_dBc"] < -60, row
files=list(p.glob("*.wav"))
assert len(files)==69
for path in files:
    with wave.open(str(path)) as f:
        assert f.getframerate()==int(path.name.split("_")[0])
        assert f.getnchannels()==2 and f.getnframes()==2*f.getframerate()
        a=np.frombuffer(f.readframes(f.getnframes()),"<i2")/32768.
        assert abs(np.sqrt(np.mean(a*a))-.08)<.0001,path
print("PASS 69 stereo files and nine 4x residual checks")
