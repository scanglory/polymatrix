"""Exercise the line-output mixer protocol with the packaged VST3."""
from pathlib import Path
import sys

import numpy as np
from mixer_abx import render
from scipy.io import wavfile

from mixer_sweep import analyze, marks, measure

plugin = Path(sys.argv[1]).resolve()
folder = Path("build/mixer-sweep")
folder.mkdir(exist_ok=True)
midi = Path("build/Reference/Mixer.mid").read_bytes()
for tones in (1,2):
    for mark,level in zip(marks,(.2,.4,.6,.8,1.)):
        samples,_ = render(plugin,48000,tones,level,"Asymmetric",midi)
        wavfile.write(folder/f"Mixer-{tones}-{mark}.wav",48000,samples)
rows = analyze(folder, folder/"software.csv")
assert len(rows)==30
for i in (0, 15):
    levels = np.array([r[4] for r in rows[i:i+15]]).reshape(5, 3).mean(axis=1)
    assert np.all(np.diff(levels)>0)
    print("Oscillators", i//15+1, "relative dB", levels.round(2))
for rate in (48000, 96000):
    fixture = np.zeros((rate*9, 2))
    x = np.arange(rate*3//2)/rate
    y = sum(level*np.sin(2*np.pi*hz*x) for hz, level in
            [(220, .2), (330, .1), (550, .02), (110, .002)])
    for onset in (1, 4, 7):
        fixture[rate*onset:rate*onset+len(x)] = y[:, None]
    for row in measure(rate, fixture, 2):
        assert np.allclose(np.array(row)[[1,4,5,6,7]], [220,330,-6.0206,-20,-40], atol=.01)
    print(rate, "Hz known fundamentals, sum and difference bands PASS")
for bad in (samples*0, samples*1000, np.roll(samples, 48000, axis=0), samples[:10000]):
    try:
        measure(48000, bad, 2)
    except ValueError:
        continue
    raise AssertionError("Invalid capture accepted")
try:
    measure(48000, samples, 1)
except ValueError:
    pass
else:
    raise AssertionError("Unexpected second oscillator accepted")
print("VST3 line-output sweep, ten recordings and three repeats per setting PASS")
