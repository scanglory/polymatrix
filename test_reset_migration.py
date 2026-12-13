"""Simulate a state predating the allocation parameter, preserving chunk offsets."""
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from pedalboard import load_plugin
import numpy as np

plugin = str(Path(sys.argv[1]).resolve())
events = [(bytes([144,k,100]),i*.07) for i,k in enumerate([48,55,60,64,72])]
with TemporaryDirectory() as folder:
    file = Path(folder)/"Old.vstpreset"
    synth = load_plugin(plugin)
    saved = synth.preset_data
    assert saved.count(b'id="allocation"')==1
    # An unknown ID is ignored during load, leaving allocation absent.
    file.write_bytes(saved.replace(b'id="allocation"', b'id="unusedSlot"'))
    synth.voice_allocation = "Rotate"
    synth.load_preset(str(file))
    assert synth.voice_allocation == "Stack all"
    ref = load_plugin(plugin)
    ref.voice_allocation = "Stack all"
    def play(p):
        return p(events,duration=.65,sample_rate=48000,buffer_size=127)
    assert np.array_equal(play(synth),play(ref))
    print("Missing allocation restores legacy stack audio PASS")
    for choice in synth.parameters["voice_allocation"].valid_values:
        ref.voice_allocation = choice
        file.write_bytes(ref.preset_data)
        synth.load_preset(str(file))
        assert synth.voice_allocation == choice
        assert np.array_equal(play(synth),play(ref)), choice
        print(choice,"explicit saved allocation and playback PASS")
