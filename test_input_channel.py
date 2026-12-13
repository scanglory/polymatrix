"""VST3 channel selector, held-note cleanup and playback continuity."""
import sys
from pathlib import Path
import numpy as np
from pedalboard import load_plugin
plugin=str(Path(sys.argv[1]).resolve())
p=load_plugin(plugin)
p.voice_mode="Mono"
p.amp_sustain=1.
p.release=10.
p.wave="Sine"
p.detune=0.
p.delay=0.
def note(channel,key):
    return (bytes([143+channel,key,100]),0.)
def play(events,first=True):
    a=p(events,duration=.25,sample_rate=sr,buffer_size=127,reset=first)[0]
    assert np.isfinite(a).all()
    return a
for sr in (44100,48000,96000):
    p.midi_input_channel="All"
    ref=play([note(1,57)])
    assert np.std(ref)>.01
    for channel in range(1,17):
        p.midi_input_channel=str(channel)
        state=p.raw_state
        p.midi_input_channel="All"
        p.raw_state=state
        assert p.midi_input_channel==str(channel)
        other=channel%16+1
        x=play([note(channel,57),note(other,70)])
        assert np.array_equal(x,ref),(sr,channel,np.std(x-ref))
        def wheel(c):
            return play([note(channel,57),(bytes([223+c,0,112]),.05)])
        assert np.array_equal(wheel(other),ref)
        assert np.std(wheel(channel)-ref)>.001
        muted=play([note(other,70)])
        assert np.max(abs(muted))<.0001,(sr,channel,np.std(muted))
    p.midi_input_channel="1"
    x=play([note(1,57),(bytes([176,64,127]),.025),(bytes([128,57,0]),.08)])
    assert np.std(x[-3000:])>.01
    p.midi_input_channel="16"
    assert np.max(abs(play([],False)[-3000:]))<.0001
    assert np.std(play([note(16,60)],False))>.01
    print(sr,"Hz channels 1-16, note and bend isolation, recalled selection and sustained channel switch PASS",flush=True)
p.load_preset(str(Path("build/independent/Trace.vstpreset").resolve()))
sr=48000
p.midi_input_channel="All"
play([])
ref=play([],False)
p.midi_input_channel="1"
play([])
p.midi_input_channel="16"
assert np.array_equal(play([],False),ref) and np.std(ref)>.001
print("Independent sequence uninterrupted by live MIDI channel switch PASS")
