"""Compare the stock trap bell with its attenuator ring modulation patch."""
from rack_compare import compare, np, rate, root, wavfile

pair = []
assert (root/"atlanta/Glass.mid").read_bytes() == (root/"alloy/Glass.mid").read_bytes()
for folder in ("atlanta", "alloy"):
    audio = np.fromfile(root/f"{folder}/Glass.f32", dtype="<f4").reshape(-1, 2)
    assert audio.shape == (rate*30, 2) and np.isfinite(audio).all()
    clip = audio[:rate*15//4].copy()
    clip[-2400:] *= np.linspace(1, 0, 2400)[:, None]
    pair.append(clip)
pair, metrics = compare(pair)
for i, (name, audio, (lufs, peak)) in enumerate(zip(("Glass", "Glass-Alloy"), pair, metrics)):
    print(f"{i*3.75:.2f}s {name} {lufs:.2f} LUFS {peak:.2f} dBTP")
    wavfile.write(root/f"{name}-solo.wav", rate, audio.astype("float32"))
delta = np.std(pair[0]-pair[1],axis=0)
assert min(delta) > .001
print("Same MIDI at 128 BPM, stereo RMS difference", delta.round(6))
wavfile.write(root/"Glass-Alloy.wav", rate, np.rint(np.concatenate(pair)*32767).astype("<i2"))
