"""Play the first Pairs phrase twice to expose the returning bass note."""
from pathlib import Path
import sys
import mido
import numpy as np
from pedalboard import load_plugin
from scipy.io import wavfile
from rack_compare import compare

plugin = Path(sys.argv[1]).resolve()
events = []
time = 0.
for msg in mido.MidiFile("build/Reference/Pairs.mid"):
    time += msg.time
    if time >= 7.5:
        break
    if not msg.is_meta:
        events.append((bytes(msg.bytes()), time-1.))
assert len(events) == 10 and events[0][1] == 0.
clips = []
for policy in ("Paired", "Update + recall"):
    p = load_plugin(str(plugin))
    p.voice_mode = "Four notes"
    p.paraphonic_unison = policy
    p.wave, p.detune, p.amp_sustain, p.release = "Saw", 5., .85, 180.
    p.cutoff, p.resonance = 1350., .18
    for i in range(1,5):
        setattr(p, f"osc_{i}_level", .4)
    x = p(events, duration=6., sample_rate=48000, buffer_size=127).T
    x[-960:] *= np.linspace(1, 0, 960)[:, None]
    clips.append(x)
assert np.array_equal(clips[0][:144000], clips[1][:144000])
for clip in clips:
    print("RMS while only the original key is held", np.std(clip[235200:259200]))
assert np.std(clips[1][235200:259200]) > 10*np.std(clips[0][235200:259200])
pair, levels = compare(clips)
print("Paired then Update + recall, LUFS and dBTP", levels)
wavfile.write("build/Held-Key.wav", 48000, np.rint(np.concatenate(pair)*32767).astype("<i2"))
