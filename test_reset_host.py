"""Infer oscillator occupancy by listening to four isolated mixer channels."""
import sys
from pathlib import Path
from pedalboard import load_plugin
import numpy as np

plugin = str(Path(sys.argv[1]).resolve())
p = load_plugin(plugin)
print("Initial voice mode and allocation", p.voice_mode, p.voice_allocation)
assert p.voice_mode == "Four notes" and p.voice_allocation == "Reset"
assert p.paraphonic_unison == "Use Flow allocation"

# Release a middle note, refill, steal the oldest, then release the thief.
# A held but displaced key must remain silent until played again.
cases = {
    "Four notes": [
        (48,"1"),(55,"12"),(60,"123"),(-55,"13"),(64,"134"),
        (67,"1234"),(72,"1234"),(-72,"234"),(-60,"24"),(-64,"2"),
        (-67,""),(-48,""),(57,"1")],
    "Duo": [(48,"12"),(55,"1234"),(60,"1234"),(-60,"34"),
            (-55,""),(-48,""),(57,"12")],
    "Mono": [(48,"1234"),(55,"1234"),(-55,"1234"),(-48,""),(57,"1234")],
}
# Expected pitches in oscillator order, independent of the engine's slot table.
targets = {
    "Four notes": [(48,), (48,55), (48,55,60), (48,0,60), (48,0,60,64),
                   (48,67,60,64), (72,67,60,64), (0,67,60,64), (0,67,0,64),
                   (0,67), (), (), (57,)],
    "Duo": [(48,48), (48,48,55,55), (60,60,55,55), (0,0,55,55),
            (), (), (57,57)],
    "Mono": [(48,)*4, (55,)*4, (48,)*4, (), (57,)*4],
}
for mode, steps in cases.items():
    events = [(bytes([144 if n>0 else 128,abs(n),100]),i*.25)
              for i,(n,_) in enumerate(steps)]
    for osc in range(1,5):
        p = load_plugin(plugin)
        p.voice_mode = mode
        p.wave, p.detune, p.amp_sustain, p.release = "Triangle", 0., 1., 10.
        for i in range(1,5):
            setattr(p,f"osc_{i}_level",.6 if i==osc else 0.)
        q = load_plugin(plugin)
        q.raw_state = p.raw_state
        def play(synth, block):
            return synth(events,duration=len(steps)*.25,sample_rate=48000,buffer_size=block)[0]
        audio = play(p,127)
        assert np.array_equal(audio,play(q,512))
        for i,(n,active) in enumerate(steps):
            x = audio[i*12000+7200:(i+1)*12000]
            rms = np.std(x)
            assert (rms>.001 if str(osc) in active else rms<.0001), (mode,osc,i,n,rms)
            if str(osc) in active:
                expected = 440*2**((targets[mode][i][osc-1]-69)/12)
                hz = np.argmax(abs(np.fft.rfft(x*np.hanning(len(x)), n=48000)))
                assert abs(hz-expected)<4, (mode,i,osc,hz,expected)
    print(mode,4*len(steps),"isolated oscillator pitch and silence windows, state and block size PASS")

# Drone should open the first key group on a fresh instance without MIDI.
for mode, group in (("Four notes",1),("Duo",2),("Mono",4)):
    p = load_plugin(plugin)
    p.voice_mode, p.vca_mode = mode,"Drone"
    for osc in range(1,5):
        for i in range(1,5):
            setattr(p,f"osc_{i}_level",.6 if i==osc else 0.)
        x = p([],duration=.25,sample_rate=48000,buffer_size=127)
        rms = np.std(x[:,-4800:])
        assert (rms>.001 if osc<=group else rms<.0001), (mode,osc,rms)
    print(mode,"initial drone group PASS")
