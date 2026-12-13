"""Changing the next note's policy should leave the current chord intact."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())

def play(mode, paired, change, rate, block):
    p = load_plugin(bundle)
    p.voice_mode = mode
    p.wave, p.detune, p.amp_sustain, p.release = "Triangle", 0., 1., 1000.
    p.delay, p.feedback = 0., 0.
    if paired:
        p.paraphonic_unison = "Paired"
    else:
        p.voice_allocation = "Reset"
    def section(events):
        return p([(bytes([status, key, 100]), t) for t, status, key in events],
                 duration=.25, sample_rate=rate, buffer_size=block, reset=False)
    keys = [48,55,60,64,72] if mode == "Four notes" else [48,55,72]
    if change in ("control", "count"):
        if paired:
            p.paraphonic_unison = "Paired + recall"
        else:
            p.voice_allocation = "Reset + recall"
    attack = section([(.03*i,144,k) for i,k in enumerate(keys)])
    if change == "live":
        if paired:
            p.paraphonic_unison = "Paired + recall"
        else:
            p.voice_allocation = "Reset + recall"
    held = section([])
    recalled = section([(.01,128,72)])
    release = section([(.08,128,k) for k in keys[:-1]])
    if change == "live":
        if paired:
            p.paraphonic_unison = "Paired + update"
        else:
            p.voice_allocation = "Rotate"
    if change == "count":
        p.voice_mode = "Duo" if mode == "Four notes" else "Four notes"
    tail = section([])
    if len(sys.argv) == 3:
        from scipy.io import wavfile
        audio = np.concatenate([attack, held, recalled, release, tail,
                                section([]), section([]), section([])],axis=1)
        assert np.max(abs(audio)) < 1 and np.isfinite(audio).all()
        wavfile.write(sys.argv[2],rate,audio.T)
        return
    return held, recalled, tail

if len(sys.argv) == 3:
    play("Four notes", True, "live", 48000, 127)
    sys.exit(0)

for rate, block in ((48000,127),(44100,512),(96000,64)):
    for mode in ("Four notes","Duo"):
        for paired in (False,True):
            baseline = play(mode, paired, "off", rate, block)
            live = play(mode, paired, "live", rate, block)
            assert np.array_equal(live[0],baseline[0]), "held chord moved"
            assert np.max(abs(live[1]-baseline[1])) > .001, "no recall"
            # Start with recall already enabled as an independent tail control.
            control = play(mode, paired, "control", rate, block)
            assert np.array_equal(live[1],control[1]), "wrong restored note"
            assert np.array_equal(live[2],control[2]), "release changed"
            assert np.isfinite(live).all() and np.max(abs(live[2][:,-1000:])) > .0001, "tail lost"
            count = play(mode, paired, "count", rate, block)
            assert np.array_equal(count[2],control[2]), "voice count changed release"
            print(rate, block, mode, "paired" if paired else "regular",
                  "held null, live recall, allocation and voice count release null PASS",flush=True)
