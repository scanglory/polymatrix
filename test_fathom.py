"""Play the actual ZIP assets. Report offline timing separately from DAW performance."""
from pathlib import Path
import sys
from time import perf_counter
from zipfile import ZipFile
import io
import mido
import numpy as np
from pedalboard import load_plugin

bundle=str(Path(sys.argv[1]).resolve())
with ZipFile("build/Bentriarch-Fathom.zip") as z:
    assert z.testzip() is None
    presets=[z.read("Fathom "+side+".vstpreset") for side in ("A","B")]
    midi=mido.MidiFile(file=io.BytesIO(z.read("Fathom.mid")))
    assert abs(midi.length-3.75)<1.e-6
    events=[]
    t=0.
    for message in midi:
        t+=message.time
        if not message.is_meta:
            events.append((bytes(message.bytes()),t))
assert len(events)==16 and len([e for e,t in events if e[0]==144])==8

def play(p):
    return p(events,duration=3.75,sample_rate=48000,buffer_size=128).T.copy()

a,b=[load_plugin(bundle) for _ in range(2)]
for p,data in zip((a,b),presets):
    p.preset_data=data
    assert p.deep_tone
    expected=play(p)
    p.deep_tone=False
    assert np.array_equal(expected,play(p))
    p.deep_tone=True
a.tone_a_to_b=b.tone_a_to_b=50.
err=np.max(abs(play(a)-play(b)))
assert err<1.e-4,err
print("ZIP, two presets, eight-note MIDI, direct endpoint nulls and midpoint peak error",err,"PASS",flush=True)
samples={False:[],True:[]}
for i in range(6):
    for deep in [bool(i%2),not bool(i%2)]:
        a.deep_tone=deep
        t0=perf_counter()
        x=play(a)
        elapsed=perf_counter()-t0
        assert np.isfinite(x).all() and np.max(abs(x))<1
        if i:
            samples[deep].append(elapsed)
for mode,values in samples.items():
    print("Deep Tone",mode,"offline median for 3.75 s at 48 kHz / 128 frames",
          round(float(np.median(values)),4),"s, five renders")
