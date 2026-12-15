"""Check cutoff jack normalization on actual VST3 renders and old sessions."""
import sys
from pathlib import Path
import numpy as np
from pedalboard import load_plugin

old,new = (str(Path(p).resolve()) for p in sys.argv[1:])
events = [(bytes([144, 57, 100]), .01)]

def make(path):
    p = load_plugin(path)
    # Match 0.32 so oscillator allocation cannot mask a cutoff routing fault.
    p.voice_allocation = "Stack all"
    p.spacing = p.resonance = p.detune = p.delay = 0.
    p.cutoff = 420.
    p.attenuator_1_input = "DC"
    p.attenuator_1_amount = .45
    p.attenuator_1_destination = "Cutoff 1"
    p.route_1_input = "DC"
    return p

def play(p):
    audio = p(events, duration=.35, sample_rate=rate, buffer_size=block)
    assert np.isfinite(audio).all() and np.std(audio) > .0001
    return audio

for rate, block in [(44100,32),(48000,127),(96000,512)]:
    first = make(new)
    assert first.link_cutoff_cv
    linked = play(first)
    assert np.array_equal(linked[0],linked[1])
    prior = make(old)
    legacy = play(prior)
    assert np.array_equal(legacy[0],linked[0])
    assert np.std(legacy[1]-linked[1])>.001
    dead = make(new)
    dead.route_1_destination = "Cutoff 2"
    dead.route_1_amount = 0.
    assert np.array_equal(play(dead),legacy)
    other = make(new)
    other.route_1_destination = "Cutoff 2"
    other.route_1_amount = -.25
    independent = play(other)
    assert np.array_equal(independent[0],linked[0])
    assert np.std(independent[1]-legacy[1])>.001
    for state, expected, flag in [(prior.raw_state, legacy, False),
                                  (first.raw_state, linked, True)]:
        recalled = make(new)
        recalled.link_cutoff_cv = not flag
        recalled.raw_state = state
        assert bool(recalled.link_cutoff_cv) == flag
        assert np.array_equal(play(recalled),expected)
    print(rate,block,"linked, silent cable, independent second input and 0.32 and current recall PASS")
