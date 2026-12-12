"""Exercise sample-and-hold, CC11 and route recall through the packaged VST3."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())
for rate in (44100, 48000, 96000):
    plugin = load_plugin(bundle)
    plugin.arpeggiator = True
    plugin.tapped_tempo = 128.
    plugin.main_rate = .07
    plugin.lfo_sync = "Step gate"
    plugin.route_1_input = "Sample & hold"
    plugin.route_1_destination = "Cutoff 1"
    plugin.route_1_amount = .45
    plugin.route_2_input = "Expression"
    plugin.route_2_destination = "Cutoff 2"
    plugin.route_2_amount = -.45
    plugin.route_3_input = "Step velocity"
    plugin.route_3_destination = "Delay mix"
    plugin.route_3_amount = .22
    state = plugin.raw_state

    def render(size, pedal=True, sync=True):
        p = load_plugin(bundle)
        p.raw_state = state
        if not sync:
            p.lfo_sync = "Free"
        events = [(bytes([144, 48, 105]), .05), (bytes([144, 60, 83]), .08)]
        if pedal:
            events.append((bytes([176, 11, 127]), .35))
        return p(events, duration=.95, sample_rate=rate, buffer_size=size)

    a = render(127)
    other = render(512)
    assert np.isfinite(a).all()
    b, c = render(127, pedal=False), render(127, sync=False)
    assert np.array_equal(b, render(512, pedal=False))
    # VST3 CC events may be delivered on host buffer boundaries.
    offsets = []
    for audio, size in [(a,127), (other,512)]:
        assert np.array_equal(audio[0], b[0])
        start = int(np.flatnonzero(audio[1]!=b[1])[0])
        offsets.append(start-round(.35*rate))
        assert abs(offsets[-1]) <= size
    differences = [np.std(a[1]-b[1]), np.std(a[0]-c[0])]
    print(rate, "Hz notes and modulation identical at 127/512. CC11 response offsets in samples",
          offsets, "RMS deltas (pedal, sync)", np.round(differences, 5), flush=True)
    assert min(differences) > .0001
