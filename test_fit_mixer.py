"""Synthetic recovery and negative controls. No physical measurements."""
import shutil
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
from scipy.io import wavfile
from fit_mixer import MARKS, fit


def reject(folder, reason):
    try:
        fit(folder)
    except ValueError as e:
        assert reason in str(e), str(e)
    else:
        raise AssertionError(reason)


def generate(folder, sr, linear=False, variation=False):
    rng = np.random.default_rng(31)
    for prefix in ("Fit","Check"):
        for mark, gain in zip(MARKS, gains):
            phase = np.arange(sr*2)*(220+rng.uniform(-.05,.05))/sr + rng.random()
            x = 4*abs(phase%1-.5)-1
            if variation and mark=="17":
                x *= .96 if prefix=="Check" else .98
            z = gain*x
            # Independent piecewise expression for known asymmetric saturation.
            y = z.copy()
            if not linear:
                for sign, rail in ((-1,.78),(1,1.68)):
                    mask = sign*z > .69*rail
                    y[mask] = sign*rail*(.69+.31*np.tanh((sign*z[mask]/rail-.69)/.31))
            audio = np.column_stack([x,y])*.25+rng.normal(0,.00001,(len(x),2))
            wavfile.write(folder/f"{prefix}-{mark}.wav",sr,audio.astype("float32"))


gains = [.05, .25, .62, 1.18, 1.86]
with TemporaryDirectory() as tmp:
    folder=Path(tmp)
    for rate in (48000,96000):
        generate(folder,rate)
        report=fit(folder)
        assert abs(report["negative_limit"]+.78)<.01
        assert abs(report["positive_limit"]-1.68)<.01
        assert abs(report["knee_fraction"]-.69)<.01
        for mark, gain in zip(MARKS,gains):
            assert abs(report["settings"][mark]["gain"]-gain)<.005
        worst=max(row["check_relative_rms"] for row in report["settings"].values())
        assert worst<.01
        print(rate,"Hz synthetic gain and knee recovery, held-out max relative RMS",round(worst,6),"PASS")
        generate(folder,rate,variation=True)
        report=fit(folder)
        error=report["settings"]["17"]["check_relative_rms"]
        print(rate,"Hz fixed rails with oscillator variation, relative RMS",round(error,6))
        assert error < .001 and abs(report["negative_limit"]+.78)<.005
    # Held-out audio must affect the validation error without refitting.
    path = folder/"Check-17.wav"
    rate, audio = wavfile.read(path)
    audio[:,1]*=.8
    wavfile.write(path,rate,audio)
    changed=fit(folder)
    assert changed["positive_limit"] == report["positive_limit"]
    assert changed["settings"]["17"]["check_relative_rms"] > .2
    print("Held-out gain error detected without changing fitted limit PASS")
    shutil.copyfile(folder/"Fit-17.wav", folder/"Check-17.wav")
    reject(folder, "independently recorded")
    generate(folder,48000,True)
    reject(folder, "Cannot resolve")
    print("Reused WAV and unidentified knees rejected PASS")
