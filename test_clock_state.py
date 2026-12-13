"""Check the shipping VST3 labels and independent mode recall in another host."""
from pathlib import Path
import sys
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())
p = load_plugin(bundle)
fields = ("midi_clock_input", "midi_clock_output")
modes = ("Off", "Clock", "Clock + Run")
for field, direction in zip(fields, ("in", "out")):
    expected = [f"MIDI {direction} - {m}" for m in modes]
    assert p.parameters[field].valid_values == expected, p.parameters[field]
    assert getattr(p, field) == expected[0]
for a in modes:
    for b in modes:
        p.midi_clock_input, p.midi_clock_output = f"MIDI in - {a}", f"MIDI out - {b}"
        snapshot = p.raw_state
        p.midi_clock_input = "MIDI in - Off"
        p.midi_clock_output = "MIDI out - Off"
        p.raw_state = snapshot
        assert p.midi_clock_input == f"MIDI in - {a}"
        assert p.midi_clock_output == f"MIDI out - {b}"
print("MIDI clock labels, Off defaults and nine input/output state combinations PASS")
