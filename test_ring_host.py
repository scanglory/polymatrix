"""Check folded products of high sine pairs with a direct VCA patch."""
from pathlib import Path
import sys

import numpy as np
from pedalboard import load_plugin


def play(bundle, sr, key, block, clean=None):
    p = load_plugin(str(bundle))
    p.voice_mode = "Mono"
    p.wave = "Sine"
    p.detune = 0.
    p.amp_sustain = 1.
    p.attenuator_1_input = "Osc 1"
    p.attenuator_1_control = "Osc 2"
    p.attenuator_1_audio_out = "VCA 1"
    p.osc_1_range = "4 ft" if sr == 96000 else "8 ft"
    p.osc_2_range = "2 ft" if sr == 96000 else "4 ft"
    assert p.utility_oversampling
    if clean is not None:
        p.utility_oversampling = clean
    x = p([(bytes([144, key, 100]), 0.)], duration=.5, sample_rate=sr, buffer_size=block)
    return x[0, -sr//4:]


def levels(samples, sr, key):
    f = 440*2**((key-69)/12)*(2 if sr==96000 else 1)
    assert f*2 < .45*sr
    spectrum = abs(np.fft.rfft(samples*np.hanning(len(samples))))
    def db(hz):
        k = round(hz/4)
        return 20*np.log10(np.linalg.norm(spectrum[k-3:k+4])/len(samples))
    return db(f), db(min(3*f, sr-3*f))-db(f)


if __name__ == "__main__":
    bundle = Path(sys.argv[1]).resolve()
    for sr in (44100, 48000, 96000):
        for key in (107, 120, 121, 122):
            x = play(bundle, sr, key, 127)
            base, relative = levels(x, sr, key)
            old = play(bundle,sr,key,512,False)
            _, prior = levels(old,sr,key)
            assert np.isfinite(base) and -26 < base < -25
            assert abs(prior) < .1
            if key==107:
                assert abs(relative)<.1
            else:
                assert relative < -70
            if key==120:
                assert np.array_equal(x,play(bundle,sr,key,512))
            print(sr, key, "sum" if key==107 else "fold", "1x / 4x dBc", round(prior,2), round(relative,2), "PASS", flush=True)
