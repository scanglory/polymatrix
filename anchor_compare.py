"""Match four stereo excerpts, then fold the final pair down at unchanged gain."""
from rack_compare import measure, np, rate, root, wavfile

folder = root / "anchor"
tags = ("Bypass", "Center", "Wide", "Anchor")
clips = []
for tag in tags:
    x = np.fromfile(folder / (tag.lower()+".f32"), dtype="<f4").reshape(-1, 2)
    assert x.shape == (180000, 2)
    x[:96] *= np.linspace(0, 1, 96)[:, None]
    x[-480:] *= np.linspace(1, 0, 480)[:, None]
    clips.append(x)
levels = list(map(measure, clips))
target = min(-20., *(i-p-2 for i,p in levels))
for _ in range(3):
    for x,(i,_) in zip(clips, levels):
        x *= 10**((target-i)/20)
    levels = list(map(measure, clips))
    if np.ptp([i for i,_ in levels]) < .1:
        break
assert np.ptp([i for i,_ in levels]) < .1 and max(p for _,p in levels) < -1
for tag,x,(i,p) in zip(tags, clips, levels):
    print(tag, i, "LUFS", p, "dBTP")
    wavfile.write(folder / (tag+".wav"), rate, x)
mono = [np.repeat(x.mean(axis=1, keepdims=True), 2, axis=1) for x in clips[-2:]]
reel = np.concatenate(clips + mono)
assert np.max(abs(reel)) < 1
wavfile.write(root / "Bass-Anchor.wav", rate, np.rint(reel*32767).astype("<i2"))
