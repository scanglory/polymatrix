"""Check the optional oscillator offsets and routing on a loaded VST3."""
import sys
from pathlib import Path
import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())
for rate in (44100, 48000, 96000):
    for shape in ("Square", "Pulse", "Saw"):
        def play(p, block):
            y = p([(bytes([144,57,100]),.05)],duration=.5,sample_rate=rate,buffer_size=block)
            assert np.isfinite(y).all() and .001 < np.max(abs(y)) < 1
            return y

        p = load_plugin(bundle)
        p.wave = shape
        p.osc_1_mod_source = "Osc 2"
        p.osc_1_pwm_source = "Aux LFO"
        p.osc_1_pulse_depth = .08
        p.osc_1_linear_fm = 12.
        assert not p.offset_square_and_pulse
        stock = play(p,127)
        p.offset_square_and_pulse = True
        q = load_plugin(bundle)
        q.raw_state = p.raw_state
        assert q.offset_square_and_pulse and q.osc_1_pwm_source == "Aux LFO"
        assert q.osc_1_mod_source == "Osc 2"
        offset = play(q,512)
        assert np.array_equal(offset,play(p,127))
        rms = float(np.mean((offset-stock)**2)**.5)
        print(rate, shape, "offset difference RMS", round(rms,7),
              "independent FM/PWM, 127/512 and recall PASS",flush=True)
        assert (rms==0 if shape=="Saw" else rms>1e-5)
