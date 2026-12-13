"""Compare pre-skin and reskinned VST3s with identical factory notes and states."""
from pathlib import Path
import sys

import mido
import numpy as np
from pedalboard import load_plugin

original, current = [Path(p).resolve() for p in sys.argv[1:]]
for name in ('After Hours 808','Dusk','Glass','Night Shift pluck'):
    bank = original.parent/'Factory sounds'
    state = (bank/(name+'.vstpreset')).read_bytes()
    events,at = [],0.
    start = None
    for msg in mido.MidiFile(bank/(name+'.mid')):
        at += msg.time
        if start is None and msg.type=='note_on' and msg.velocity:
            start = at
        if not msg.is_meta and start is not None and at-start<3.75:
            events.append((bytes(msg.bytes()),at-start))
    assert events,name
    renders = []
    for bundle in (original,current):
        p = load_plugin(str(bundle))
        p.preset_data = state
        assert p.preset_data == state
        audio = p(events,duration=3.75,sample_rate=48000,buffer_size=127)
        assert np.isfinite(audio).all() and np.max(abs(audio))>.0001,(name,bundle)
        renders.append(audio)
    assert np.array_equal(*renders),name
    print(name,'48000 Hz, 127 samples, 3.75 seconds, identical preset bytes and stereo output PASS',flush=True)
