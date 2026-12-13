"""Render identical overlapping Wide Body 808 MIDI through two VST3 builds."""
from pathlib import Path
import sys
from pedalboard import load_plugin
from anchor_beat import mix_bass, np, rate, root
from phrase_compare import phrase, export

old, new = (Path(arg).resolve() for arg in sys.argv[1:])
preset = old.parent/"Factory sounds"/"Wide Body 808.vstpreset"
dest = root/"overlap"
dest.mkdir(exist_ok=True)
midi = phrase(dest/"Overlap.mid", ((30,0,3.5),(30,3,9),(37,10,11.75),(33,13,15.5),
                          (30,16,18),(30,17,22),(42,21,22.5),(33,24,26.5),
                          (33,26,27.75),(30,28,31.75)))
bass = []
for bundle in (old,new):
    p = load_plugin(str(bundle))
    p.load_preset(str(preset))
    x = p(midi,duration=3.75,sample_rate=rate,buffer_size=127).T
    assert np.isfinite(x).all() and .01 < np.max(abs(x)) < 1.
    bass.append(x)
# First note-off at step 3.5. Check the raw bass before mix gain.
assert np.array_equal(bass[0][:19687],bass[1][:19687])
levels = [np.sqrt(np.mean(x[36000:48000]**2)) for x in bass]
print("Bass RMS 750–1000 ms", *(round(float(v),6) for v in levels))
assert levels[1] > max(.001,2*levels[0])
export(dest, "Overlap-Beat", ("Previous","Current"), *mix_bass(bass))
