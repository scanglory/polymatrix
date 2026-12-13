"""Verify continuous mixer automation with the rack and Deep Tone off."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

plugin = str(Path(sys.argv[1]).resolve())
def scene(name):
    p = load_plugin(plugin)
    assert not p.morph_mixer
    p.load_preset(str(Path(f"build/deep/Cinder {name}.vstpreset").resolve()))
    assert p.morph_mixer and not p.deep_tone and not p.rack_on
    return p

for sr in (44100,48000,96000):
    def render(p,block):
        x = p([(bytes([144,42,110]),.01)],duration=.27,sample_rate=sr,buffer_size=block)
        assert np.isfinite(x).all() and .001 < abs(x).max() < 1
        return x
    a,b = scene("A"),scene("B")
    assert a.mixer_curve=="Symmetric" and b.mixer_curve=="Asymmetric"
    clips = []
    for level in (0,25,50,75,100):
        a.tone_a_to_b = b.tone_a_to_b = float(level)
        x = render(a,127)
        assert np.max(abs(x-render(b,512)))<1.e-4
        q = load_plugin(plugin)
        q.raw_state = a.raw_state
        assert q.morph_mixer and np.array_equal(x,render(q,64))
        if clips:
            assert np.std(x-clips[-1])>.0001
        clips.append(x)
    a.morph_mixer = False
    bypass = abs(render(a,127)-clips[0]).max()
    print(sr,"Hz opposite endpoint with morph disabled",bypass,flush=True)
    assert bypass < 1.e-5
    a.tone_a_to_b = 0.
    assert np.array_equal(render(a,127),clips[0])
    a.morph_mixer = True
    a.mixer_curve = "Asymmetric"
    a.tone_a_to_b = 50.
    half = render(a,127)
    a.morph_mixer = False
    a.mixer_taper,a.mixer_negative_limit,a.mixer_positive_limit,a.mixer_knee = 2.06,.345,.755,.65
    diff = abs(half-render(a,127)).max()
    assert diff<.0001,diff
    print(sr,"Hz five mixer positions, direction, restore, bypass and profile midpoint error",diff,"PASS",flush=True)
    def move(side,block):
        p = scene(side)
        pieces = []
        for i,value in enumerate((0,100,25,75,50,0,100,0,100)):
            p.tone_a_to_b = float(value)
            pieces.append(p([(bytes([144,36,110]),0.)] if not i else [],
                            duration=.04,sample_rate=sr,buffer_size=block,reset=False))
        return np.concatenate(pieces,axis=1)
    x = move("A",127)
    assert np.array_equal(x,move("A",512))
    assert np.max(abs(x-move("B",64))) < .0001
    boundary = np.arange(1,9)*round(.04*sr)
    peak = np.max(abs(np.diff(x,axis=1)[:,boundary-1]))
    assert np.isfinite(x).all() and abs(x).max()<1 and peak < .03,peak
    print(sr,"Hz held 808 reversals, maximum sample change at automation events",peak,"PASS",flush=True)
