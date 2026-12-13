"""Render two plugin versions in separate hosts to avoid duplicate VST3 IDs."""
from pathlib import Path
import subprocess
import sys
import numpy as np
from scipy.io import wavfile

old, new = sys.argv[1:]
takes = []
for plugin, label in ((old, "before"), (new, "after")):
    path = Path("build") / f"assignment-{label}.wav"
    subprocess.run([sys.executable, "test_live_assignment.py", plugin, path], check=True)
    rate, x = wavfile.read(path)
    assert rate == 48000 and x.shape == (96000,2)
    takes.append(x)
    rms = np.sqrt(np.mean(x[52800:60000].astype(float)**2))
    print(label, "release RMS 1.10–1.25 s", round(20*np.log10(max(rms, 1e-9)),2),
          "dBFS (reporting floor -180 dBFS)")
a,b = takes
assert np.array_equal(a[:12000], b[:12000])
assert np.max(abs(a[12000:24000]-b[12000:24000])) > .001
assert np.linalg.norm(b[52800:60000]) > 10*np.linalg.norm(a[52800:60000])
out = np.concatenate(takes)
wavfile.write("build/Voice-Release.wav", rate, np.round(out*26000/abs(out).max()).astype(np.int16))
print("Same gain, sample-identical first 250 ms PASS")
