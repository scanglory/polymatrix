"""Measure 10/50/90% pitch crossings for Glide.mid without assuming a curve."""
import argparse
from pathlib import Path
import numpy as np
from scipy.io import wavfile


def measure(rate, x):
    if x.ndim != 1 or rate not in (44100, 48000, 96000) or len(x) < 10*rate:
        raise ValueError("Need aligned mono Glide.mid take, at least ten seconds")
    if x.dtype.kind == "i":
        x = x.astype(float) / (np.iinfo(x.dtype).max+1)
    if x.dtype.kind != "f" or not np.isfinite(x).all() or np.max(abs(x)) >= .999:
        raise ValueError("Use finite, unclipped signed PCM or float")
    from scipy.signal import butter, sosfiltfilt
    # Reject DC, low hum and upper harmonics before counting periods.
    y = sosfiltfilt(butter(4, [155,660], fs=rate, btype="bandpass", output="sos"), x)
    if np.std(y[:round(.8*rate)]) > .01*np.std(y[rate:9*rate]):
        raise ValueError("Missing quiet lead or excess noise")
    samples = np.where((y[:-1] < 0) & (y[1:] >= 0))[0]
    t = (samples - y[samples]/(y[samples+1]-y[samples])) / rate
    notes = 69 + 12*np.log2(1/np.diff(t)/440)
    mid = (t[1:]+t[:-1])/2
    result = []
    for at, start, end in ((2,60,72),(4,72,60),(6,60,66),(8,66,60)):
        mask = (mid >= at-.25) & (mid < at+1.75)
        ts, pitch = mid[mask]-at, notes[mask]
        if len(ts) < 400 or ts[0] > -.22 or ts[-1] < 1.7 or np.max(np.diff(ts)) > .006:
            raise ValueError(f"Missing cycles around {at} s")
        before, after = pitch[ts<-.05], pitch[ts>1.5]
        a,b = np.median(before),np.median(after)
        if max(abs(a-start),abs(b-end)) > .45 or max(np.std(before),np.std(after)) > .12:
            raise ValueError(f"Check tuning, levels and settled pitches at {at} s")
        frac = (pitch-a)/(b-a)
        if np.any((frac < -.08) | (frac > 1.08)) or np.min(np.diff(frac)) < -.04:
            raise ValueError(f"Unreliable pitch trace at {at} s")
        times = []
        for threshold in (.1,.5,.9):
            j = np.flatnonzero(frac >= threshold)[0]
            times.append(1000*np.interp(threshold,frac[j-1:j+1],ts[j-1:j+1]))
        if times[0] < -5 or times[2]-times[0] < 25:
            raise ValueError("Check alignment or increase glide duration")
        result.append(times)
    return np.array(result)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wav",type=Path)
    times = measure(*wavfile.read(parser.parse_args().wav))
    for interval,row in zip((12,-12,6,-6),times):
        print(f"{interval:+d} st 10/50/90% ms",row.round(2))
    span = times[:,2]-times[:,0]
    print("Half/octave duration ratio",round(np.mean(span[2:])/np.mean(span[:2]),3))
    print("Fraction of 10-90% time before midpoint",round(np.mean((times[:,1]-times[:,0])/span),3))
