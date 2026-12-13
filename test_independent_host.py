"""Test keyboard/sequence separation using the exported shipping VST3 seeds."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

plugin = str(Path(sys.argv[1]).resolve())
seed = Path("build/independent/Trace.vstpreset").resolve()


def play(rate, events=(), block=127, restore=False, **params):
    p = load_plugin(plugin)
    p.load_preset(str(seed))
    assert p.sequence_keyboard == "Independent" and p.arpeggiator and not p.pattern_cv_only
    for key,value in params.items():
        setattr(p,key,value)
    if restore:
        state = p.raw_state
        p = load_plugin(plugin)
        p.raw_state = state
    midi = [(bytes(event),t) for t,*event in events]
    audio = p(midi,duration=1.35,sample_rate=rate,buffer_size=block)
    assert np.isfinite(audio).all() and np.max(abs(audio)) < 1
    return audio[0]


def expect(x,at,*keys):
    z = x[round(sr*at):round(sr*(at+.12))]
    if not keys:
        assert np.std(z)<.0001,(sr,at,np.std(z))
        return
    spectrum = abs(np.fft.rfft(z*np.hanning(len(z)),sr))
    for note in keys:
        hz = round(440*2**((note-69)/12))
        assert max(spectrum[hz-3:hz+4]) > .002*len(z), (sr,at,note,np.argmax(spectrum))


for sr in (44100,48000,96000):
    y = play(sr)
    for at,key in ((.04,48),(.29,55),(.79,60),(1.04,48)):
        expect(y,at,key)
    expect(y,.55)
    assert np.array_equal(y,play(sr,block=512,restore=True))
    melody = [(.11,144,67,99),(.69,128,67,0)]
    mixed = play(sr,melody)
    assert np.array_equal(mixed,play(sr,melody,block=512,restore=True))
    expect(mixed,.3,55,67)
    expect(mixed,.55,67)
    expect(mixed,.8,60)
    for mode,note in (("First note",67),("Middle C",55)):
        keyed = play(sr,melody,sequence_keyboard=mode)
        expect(keyed,.16,note)
        expect(keyed,.41,note+7)
        expect(keyed,.82)
    silent = play(sr,pattern_cv_only=True)
    assert np.max(abs(silent))<1e-5
    direct = play(sr,melody,pattern_cv_only=True)
    assert np.array_equal(direct,play(sr,melody,arpeggiator=False))
    # A live note persists over a rest. The pattern modulates its signal.
    routed = play(sr,melody,pattern_cv_only=True,route_1_input="Step gate",
                  route_1_destination="Cutoff 1",route_1_amount=-1.)
    assert np.std(routed-direct)>.0001
    expect(routed,.55,67)
    for cc in (120,123):
        stopped = play(sr,[(.15,176,cc,0)])
        expect(stopped,.35)
        expect(stopped,1.05)
    print(sr,"Hz autonomous, live overlay, two transpose modes, CV isolation, "
          "filter patch, panic and 127/512 recall PASS",flush=True)
