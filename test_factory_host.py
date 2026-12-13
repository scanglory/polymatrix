"""Open the distributed VST3 presets and play their paired MIDI in Pedalboard."""
from pathlib import Path
import sys
import mido
import numpy as np
from pedalboard import load_plugin

plugin = Path(sys.argv[1]).resolve()
folder = plugin.parent/"Factory sounds"
presets = sorted(folder.glob("*.vstpreset"))
assert len(presets)==20 and len(list(folder.glob("*.mid")))==20
for path in presets:
    p = load_plugin(str(plugin))
    p.load_preset(str(path))
    assert p.voice_allocation == "Stack all", path
    events=[]
    time=0.
    for message in mido.MidiFile(path.with_suffix(".mid")):
        time += message.time
        if time >= 6:
            break
        if not message.is_meta:
            events.append((bytes(message.bytes()),time))
    assert events
    audio=p(events,duration=6.,sample_rate=48000,buffer_size=127)
    assert audio.shape==(2,288000) and np.isfinite(audio).all()
    peak = float(np.max(abs(audio)))
    rms = float(np.mean(audio**2)**.5)
    assert .001 < peak < 1 and rms>.0001, path
    print(f"{path.stem}: peak {peak:.5f}, RMS {rms:.5f}",flush=True)
    del p
print("20 VST3 presets and MIDI pairs loaded and sounded in Pedalboard PASS")
