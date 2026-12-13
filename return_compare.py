"""Same bell patch with the two wet delay taps routed back through the mixer."""
from rack_compare import compare, np, rate, root, wavfile

folder = root/"returns"
assert (root/"echo/Glass.mid").read_bytes() == (folder/"Glass.mid").read_bytes()
raw = [np.fromfile(root/name/"Glass.f32",dtype="<f4").reshape(-1,2)
       for name in ("echo","returns")]
a,b = raw
assert a.shape == b.shape == (rate*30,2)
assert np.isfinite(b).all() and np.max(abs(b)) < 1.
first = np.flatnonzero(np.any(a != b, axis=1))[0]/rate
assert .234 < first < .25
print("First difference at",round(first*1000,2),"ms, raw RMS delta",np.std(b-a))
section = slice(180000,540000)
bed = np.zeros((360000,2))
for stem in ("Sub","Air","Chords","Kick","Clap","Hats"):
    sr,pcm = wavfile.read(root/"atlanta"/f"{stem}.wav")
    assert sr == rate and pcm.dtype == np.int32 and pcm.shape == (1440000,2)
    bed += pcm[section].astype(float)/2147483647
gain = .34/max(np.max(abs(x[section])) for x in raw)
for tag,clips in (("Bell",[x[:360000].copy() for x in raw]),
                  ("Beat",[bed+gain*x[section] for x in raw])):
    for clip in clips:
        clip[:96] *= np.linspace(0,1,96)[:,None]
        clip[-960:] *= np.linspace(1,0,960)[:,None]
    pair,levels = compare(clips)
    for label,x,(i,peak) in zip(("Dark","Return"),pair,levels):
        print(tag,label,i,"LUFS",peak,"dBTP")
        wavfile.write(folder/f"{tag}-{label}.wav",rate,x.astype("<f4"))
    wavfile.write(root/f"Return-{tag}.wav",rate,np.rint(np.concatenate(pair)*32767).astype("<i2"))
