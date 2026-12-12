"""Level match the same Atlanta arpeggio with and without gate-synchronized modulation."""
from rack_compare import root, rate, compare
import numpy as np
from scipy.io import wavfile

folders = [root/"plain", root/"steps"]
assert (folders[0]/"Dusk.mid").read_bytes() == (folders[1]/"Dusk.mid").read_bytes()
pair = []
for folder in folders:
    x = np.fromfile(folder/"Dusk.f32", dtype="<f4").reshape(-1, 2)
    assert len(x) == rate*30
    clip = x[:rate*15//2].copy()
    clip[-2400:] *= np.linspace(1, 0, 2400)[:, None]
    pair.append(clip)
pair, metrics = compare(pair)
for t, name, x, (lufs, peak) in zip([0, 7.5], ["Plain", "Moving"], pair, metrics):
    print(f"{t:.1f}s Steps {name}, identical MIDI, {lufs:.2f} LUFS, {peak:.2f} dBTP")
    wavfile.write(root/f"steps/{name}.wav", rate, np.rint(x*32767).astype("<i2"))
wavfile.write(root/"Steps.wav", rate, np.rint(np.concatenate(pair)*32767).astype("<i2"))
