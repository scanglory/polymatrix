"""Check release timing against deliberate holds, missed gates and a brief dip."""
import numpy as np
from release_windows import tail

for rate in (44100, 48000, 96000):
    t = np.arange(2*rate)/rate
    floor = np.random.default_rng(92).normal(0, .0002, t.shape) + .01
    tone = (t >= .8)*.15*np.sin(2*np.pi*220*t)
    for ms in (0, 5, 50, 125):
        data = floor + tone*(t < 1.2+ms*.001)
        status, detected = tail(rate, data, 1.2)
        # A half-RMS crossing occurs near 75% of the way through the
        # moving window for an abrupt cut. The timestamp is the window center.
        assert status == "released" and abs(detected-ms-4)<1.5, (status, detected)
    assert tail(rate, floor, 1.2)[0] == "no clear prior note"
    assert tail(rate, floor+tone, 1.2)[0] == "still sounding"
    assert tail(rate, floor+tone*((t<1.21)|(t>1.218)), 1.2)[0] == "still sounding"
    assert tail(rate, floor+tone*((t<1.21)|(t>1.28)), 1.2)[0] == "level recovered"
    assert tail(rate, floor+tone*(t<1.16), 1.2)[0] == "early drop"
    print(rate, "Hz known holds, missing notes, dips and early release PASS")
