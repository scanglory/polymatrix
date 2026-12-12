"""Render matched pairs straight from the released presets and their MIDI."""
from pathlib import Path
import sys
import mido
import numpy as np
from pedalboard import load_plugin
from scipy.io import wavfile
from rack_compare import compare, rate, root

bundle = Path(sys.argv[1]).resolve()
sounds = bundle.parent/"Factory sounds"
length = 180000
pairs = [
    ("After Hours 808", "Weight 808", 3.75),
    ("Glass", "Glass dark echo", 0),
    ("Dusk", "Dusk pulse", 0),
    ("Haze", "Haze wide", 0),
    ("Steps", "Steps in motion", 0),
]
clips = []
for a,b,start in pairs:
    assert (sounds/(a+".mid")).read_bytes()==(sounds/(b+".mid")).read_bytes()
    messages = []
    t = 0
    end = start + length/rate
    for m in mido.MidiFile(sounds/(a+".mid")):
        t += m.time
        if t>=end:
            break
        if not m.is_meta:
            messages.append((bytes(m.bytes()), t))
    pair = []
    for name in (a,b):
        p = load_plugin(str(bundle))
        p.load_preset(str(sounds/(name+".vstpreset")))
        x = p(messages,duration=end,sample_rate=rate,buffer_size=127).T[-length:].copy()
        del p
        x[:48] *= np.linspace(0,1,48)[:,None]
        x[-2400:] *= np.linspace(1,0,2400)[:,None]
        pair.append(x)
    matched,stats = compare(pair)
    for name,clip,(lufs,peak) in zip((a,b),matched,stats):
        print(f"{len(clips)*length/rate:05.2f}s {name} {lufs:.2f} LUFS {peak:.2f} dBTP",flush=True)
        clips.append(clip)
y = np.concatenate(clips)
assert y.shape==(10*length,2) and np.max(abs(y)) < 1
wavfile.write(root/"Factory-Reel.wav",rate,np.rint(y*32767).astype("<i2"))
