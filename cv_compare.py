"""Compare the Dusk chords with the same VST3 patch and added CV connections."""
import numpy as np
from scipy.io import wavfile
from rack_compare import root, rate, compare

if (root/"atlanta/Dusk.mid").read_bytes() != (root/"cv/Dusk.mid").read_bytes():
    raise ValueError("Dusk and patched MIDI differ")
pair = []
for folder in ("atlanta", "cv"):
    x = np.fromfile(root/folder/"Dusk.f32", dtype="<f4").reshape(-1, 2)
    assert len(x) == rate*30
    clip = x[:rate*15//2].copy()
    clip[-2400:] *= np.linspace(1, 0, 2400)[:, None]
    pair.append(clip)
pair, metrics = compare(pair)
for i, (loudness, peak) in enumerate(metrics):
    print(f"{i*7.5:.1f}s {'Patched' if i else 'Normal'} {loudness:.2f} LUFS {peak:.2f} dBTP")
# Fold sixteen beats together. The pulse should show up most clearly on VCA 2.
def modulation(x):
    energy = np.sqrt(np.mean(x.reshape(16, 25, -1, 2)**2, axis=(0, 2)))
    return 20*np.log10(energy.max(axis=0) / energy.min(axis=0))


before, after = map(modulation, pair)
print(f"Identical MIDI, right beat RMS range {before[1]:.2f} to {after[1]:.2f} dB")
if after[1] < before[1]+4:
    raise ValueError("Missing right channel envelope movement")
wavfile.write(root/"Dusk-CV.wav", rate, np.rint(np.concatenate(pair)*32767).astype("<i2"))
