"""Level-match the two unprocessed bell patches against the same six stems."""
from rack_compare import compare, np, rate, root, wavfile

stems = root/"atlanta"
assert (stems/"Glass.mid").read_bytes() == (root/"alloy/Glass.mid").read_bytes()
# Four full bars from the first kick at 128 BPM.
section = slice(180000, 540000)
bed = np.zeros((360000, 2))
for name in ("Sub", "Air", "Chords", "Kick", "Clap", "Hats"):
    sr, pcm = wavfile.read(stems/f"{name}.wav")
    assert sr == rate and pcm.dtype == np.int32 and pcm.shape == (1440000, 2)
    bed += pcm[section].astype(float)/2147483647
raw = [np.fromfile(root/source/"Glass.f32", dtype="<f4").reshape(-1, 2)[section].copy()
       for source in ("atlanta", "alloy")]
bells, levels = compare(raw)
# Use a common gain for both matched bells. No master dynamics or limiting.
gain = .34 / max(np.max(abs(bell)) for bell in bells)
mixes = [bed + gain*bell for bell in bells]
for audio in mixes:
    audio[:96] *= np.linspace(0, 1, 96)[:, None]
    audio[-960:] *= np.linspace(1, 0, 960)[:, None]
pair, metrics = compare(mixes)
for i, (name, mix, (lufs, peak)) in enumerate(zip(("Glass", "Glass-Alloy"), pair, metrics)):
    print(f"{i*7.5:.1f}s {name} bell before fader {levels[i][0]:.2f} LUFS, mix {lufs:.2f} LUFS {peak:.2f} dBTP")
    wavfile.write(root/f"{name}-beat.wav", rate, mix.astype("float32"))
wavfile.write(root/"Alloy-Beat.wav", rate, np.rint(np.concatenate(pair)*32767).astype("<i2"))
