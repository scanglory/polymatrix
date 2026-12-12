"""Compare mixer and tuning separately using the same 128 BPM note events."""
import numpy as np
from scipy.io import wavfile
from rack_compare import root, rate, compare

sequence = []
for name, bar, bars, variant in (("808", 2, 2, "Asymmetric"), ("Dusk", 0, 4, "Variation")):
    midi = name + ".mid"
    if (root/"atlanta"/midi).read_bytes() != (root/"mix"/midi).read_bytes():
        raise ValueError("MIDI changed between takes")
    clips = []
    for folder in ("atlanta", "mix"):
        x = np.fromfile(root/folder/(name+".f32"), dtype="<f4").reshape(-1, 2)
        clip = x[bar*90000:(bar+bars)*90000].copy()
        fade = np.linspace(0, 1, 480)[:, None]
        clip[:480] *= fade
        clip[-480:] *= fade[::-1]
        clips.append(clip)
    pair, metrics = compare(clips)
    for tag, data, (loudness, peak) in zip(("Original", variant), pair, metrics):
        start = sum(map(len,sequence))/rate
        print(f"{start:.2f}s {name} {tag} {loudness:.2f} LUFS {peak:.2f} dBTP")
        wavfile.write(root/"mix"/f"{name}-{tag}.wav", rate, data.astype("float32"))
        sequence.append(data)
wavfile.write(root/"Mixer-and-tuning.wav", rate, np.rint(np.concatenate(sequence)*32767).astype("<i2"))
