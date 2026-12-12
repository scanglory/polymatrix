from rack_compare import root, rate, compare
from scipy.io import wavfile
import numpy as np
data = np.fromfile(root/"width.f32",dtype="<f4").reshape(2,2,180000,2)
data[:,:,-2000:,:] *= np.linspace(1,0,2000)[:,None]
for i, label in enumerate(("Square","Pulse")):
    data[:,i], metrics = compare(list(data[:,i]))
    print(label, "baseline and experiment LUFS / dBTP", metrics)
pcm = np.rint(data.reshape(2,-1,2)*32767).astype("<i2")
for name, audio in zip(("Stock","Experiment"),pcm):
    wavfile.write(root/f"Width-{name}.wav", rate, audio)
wavfile.write(root/"Width.wav",rate,np.concatenate(pcm))
