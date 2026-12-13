"""Estimate an asymmetric transfer from simultaneous oscillator/mixer taps."""
import argparse
import json
from pathlib import Path

import numpy as np
from scipy.io import wavfile
from scipy.optimize import least_squares

from mixer_capture import analyze

MARKS = ("09", "11", "13", "15", "17")


def transfer(x, gain, negative, positive, fraction):
    z = x*gain
    limit = np.where(z < 0, negative, positive)
    start = limit*fraction
    width = limit-start
    over = np.maximum(abs(z)-start, 0)
    return np.sign(z)*(np.minimum(abs(z), start)+width*np.tanh(over/width))


def read(path):
    meta = analyze(path)
    rate, data = wavfile.read(path)
    start = (len(data)-rate)//2
    data = data[start:start+rate]
    if data.dtype.kind == "i":
        data = data.astype(float)/(np.iinfo(data.dtype).max+1)
    data = data.astype(float)
    x, y = (data-data.mean(axis=0)).T / meta[4]
    # Check that both polarities cover the center and the outer portions.
    counts = np.histogram(x, bins=np.linspace(-.95, .95, 39))[0]
    if counts.min() < rate*.002:
        raise ValueError("Use a steady bipolar triangle with full sweep coverage")
    return meta, x, y


def fit(folder):
    pairs = [[read(folder/f"{prefix}-{mark}.wav") for mark in MARKS]
             for prefix in ("Fit", "Check")]
    metadata = [meta for series in pairs for meta, _, _ in series]
    if len(set(row[1] for row in metadata)) != len(metadata):
        raise ValueError("Use separate, independently recorded takes")
    if len(set(row[2] for row in metadata)) != 1:
        raise ValueError("Sample rates differ")
    levels = np.array([row[4] for row in metadata])
    if np.ptp(levels) > .05*np.mean(levels):
        raise ValueError("Reference gain changed across takes")
    # Rails stay fixed in interface units even if oscillator amplitude moves.
    # Only training recordings may determine the common reference.
    reference = float(np.median([meta[4] for meta, _, _ in pairs[0]]))
    training, check = [[(meta, x*(meta[4]/reference), y*(meta[4]/reference))
                        for meta, x, y in series] for series in pairs]
    # Use uniformly populated triangle bins for a small, robust fit.
    bins = []
    for meta, x, y in training:
        ix = np.clip(np.floor((x*(reference/meta[4])+1)*64).astype(int),0,127)
        centers = np.array([(np.median(x[ix==i]), np.median(y[ix==i]))
                            for i in np.unique(ix)])
        bins.append(centers.T)

    def residual(params):
        errors = []
        for gain, (x, y) in zip(params[:5], bins):
            difference = transfer(x, gain, *params[5:])-y
            errors.append(difference-difference.mean())
        return np.concatenate(errors)

    initial = [row[0][5] for row in training]
    # Start both knees inside the measured range so their derivatives
    # are nonzero even for an interface with a different tap gain ratio.
    maximum = max(initial)
    result = least_squares(residual, [*initial, .55*maximum, .95*maximum, .72],
                           bounds=([.00001]*5+[.05, .05, .1],
                                   [20]*5+[10, 10, .98]), loss="soft_l1", f_scale=.005)
    values = result.x
    condition = np.linalg.cond(result.jac)
    if not result.success or np.any(result.active_mask) or not np.isfinite(condition) or condition > 1e5:
        raise ValueError("Cannot resolve both knees and gains from these recordings")
    if np.any(np.diff(values[:5])<=0):
        raise ValueError("Non-increasing mixer gain across clock positions")
    report = {"units":"relative to direct oscillator peak", "fit_condition":float(condition),
              "sample_rate":metadata[0][2],
              "direct_peak":reference,
              "negative_limit":-values[5], "positive_limit":values[6],
              "knee_fraction":values[7], "settings":{}}
    for i, (meta, x, y) in enumerate(check):
        prediction = transfer(x, values[i], *values[5:])
        error = np.std(prediction-y)/np.std(y)
        report["settings"][MARKS[i]] = {
            "gain":values[i], "check_relative_rms":float(error),
            "fit_sha256":training[i][0][1], "check_sha256":meta[1]}
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    args = parser.parse_args()
    print(json.dumps(fit(args.folder),indent=2,allow_nan=False))
