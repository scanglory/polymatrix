"""Compare Wide Body 808 settings under two identical bars of Atlanta stems."""
from rack_compare import compare, np, rate, root, wavfile


def mix_bass(bass):
    section = slice(180000, 360000)
    bed = np.zeros((180000, 2))
    for name in ("Bell", "Air", "Chords", "Kick", "Clap", "Hats"):
        sr, pcm = wavfile.read(root/"atlanta"/f"{name}.wav")
        assert sr == rate and pcm.dtype == np.int32 and pcm.shape == (1440000, 2)
        bed += pcm[section].astype(float)/2147483647

    # Bars 3 and 4 in atlanta_mix.py, with the same kick ducking.
    duck = np.ones((len(bed), 1))
    for hit in (0, 10, 13, 16, 22, 28):
        start = hit*5625
        duck[start:start+16000, 0] *= 1-.83*np.exp(-23*np.arange(16000)/rate)
    gain = .48/max(np.max(abs(x)) for x in bass)
    mixes = [bed + gain*duck*x for x in bass]
    for x in mixes:
        x[:96] *= np.linspace(0, 1, 96)[:, None]
        x[-960:] *= np.linspace(1, 0, 960)[:, None]
    return compare(mixes)


if __name__ == "__main__":
    names = ("wide", "anchor")
    bass = [np.fromfile(root/"anchor"/f"{name}.f32", dtype="<f4").reshape(-1, 2)
            for name in names]
    pair, levels = mix_bass(bass)
    for name,x,(i,p) in zip(names, pair, levels):
        print(name, i, "LUFS", p, "dBTP")
        wavfile.write(root/"anchor"/f"{name}-beat.wav", rate, x.astype("<f4"))
    wavfile.write(root/"Anchor-Beat.wav", rate, np.rint(np.concatenate(pair)*32767).astype("<i2"))
