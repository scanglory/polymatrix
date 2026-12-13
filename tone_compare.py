"""Match the same VST3 phrase played with static tone and a one-bar sweep."""
from rack_compare import compare, np, rate, root, wavfile

pair = []
fade = np.linspace(0, 1, 240)[:, None]
for tag in ("A", "Sweep"):
    audio = np.fromfile(root/f"Tone-{tag}.f32", dtype="<f4").reshape(-1, 2)
    assert audio.shape == (180000, 2) and np.isfinite(audio).all()
    audio[:240] *= fade
    audio[-240:] *= fade[::-1]
    pair.append(audio)
pair, metrics = compare(pair)
for i, (name, audio, (lufs, peak)) in enumerate(zip(("A", "Sweep"), pair, metrics)):
    print(f"{i*3.75:.2f}s After Hours 808 {name} {lufs:.2f} LUFS {peak:.2f} dBTP")
    wavfile.write(root/f"Tone-{name}.wav", rate, audio.astype("float32"))
wavfile.write(root/"Tone-808.wav", rate, np.rint(np.concatenate(pair)*32767).astype("<i2"))
