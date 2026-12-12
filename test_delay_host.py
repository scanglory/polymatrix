"""Check tapped timing and state restore on the VST3 main stereo output."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())
for rate in (44100, 48000, 96000):
    plugin = load_plugin(bundle)
    plugin.tapped_tempo = 90.
    plugin.delay_source = "Arp / Tap"
    plugin.clock = "Dotted 1/4"
    plugin.left_division = "1/8"
    plugin.delay_time_cv = "CV steps"
    plugin.delay_circuit = "Dark"
    plugin.delay_motion = 0.
    plugin.delay = 1.
    plugin.feedback = 0.
    saved = plugin.raw_state
    restored = load_plugin(bundle)
    restored.raw_state = saved
    for key in ("delay_source", "delay_circuit", "delay_time_cv",
                "clock", "left_division", "tapped_tempo"):
        assert getattr(restored, key) == getattr(plugin, key), key

    def render(p, size):
        return p([(bytes([144, 60, 100]), .05), (bytes([128, 60, 0]), .1)],
                 duration=1.3, sample_rate=rate, buffer_size=size)

    audio = render(plugin, 127)
    recalled = render(restored, 512)
    assert np.isfinite(audio).all() and np.array_equal(audio, recalled)
    hits = []
    for channel, seconds in zip(audio, (.05+1/3, 1.05)):
        first = np.flatnonzero(abs(channel) > 1e-6)[0]
        hits.append(round(float(first)*1000/rate, 2))
        assert abs(first/rate-seconds) < .003, hits
    print(rate, "Hz tapped 90 BPM, wet L/R onset ms", hits,
          "state restore and 127 vs 512 frames identical")
