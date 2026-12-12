"""Measure a simultaneous mono oscillator (L) and raw mixer (R) capture."""
import argparse
import csv
import hashlib
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from scipy.signal import correlate, correlation_lags


def analyze(path):
    rate, data = wavfile.read(path)
    if rate not in (44100, 48000, 96000) or data.ndim != 2 or data.shape[1] != 2:
        raise ValueError("Use a stereo capture at 44.1, 48 or 96 kHz")
    if len(data) < rate:
        raise ValueError("At least one second of steady waveform is required")
    if data.dtype.kind == 'i':
        data = data.astype(float) / (np.iinfo(data.dtype).max + 1)
    elif data.dtype.kind != 'f':
        raise ValueError("Use signed PCM or floating point")
    if not np.isfinite(data).all() or np.max(np.abs(data)) >= .999:
        raise ValueError("Check for clipping or nonfinite values")
    center = (len(data)-rate)//2
    data = data[center:center+rate].astype(float)
    rms = np.std(data.reshape(10, -1, 2), axis=1)
    if np.min(rms) < .0001 or np.max(np.ptp(rms,axis=0)/rms.mean(axis=0)) > .1:
        raise ValueError("Check for silence, modulation or a changing capture gain")
    source, mixer = data.T
    # Use the central half of the direct waveform for small-signal gain.
    # Reject misalignment rather than treating phase error as a soft knee.
    x, y = source-source.mean(), mixer-mixer.mean()
    lags = correlation_lags(len(x),len(y))
    corr = correlate(x,y)
    local = np.abs(lags) <= rate*.001
    lag = int(lags[local][np.argmax(corr[local])])
    if abs(lag) > 1 or np.corrcoef(x,y)[0,1] < .92:
        raise ValueError("Use simultaneous positive-polarity taps with matched latency")
    scale = np.percentile(abs(x),99.9)
    middle = abs(x) < .35*scale
    slope, intercept = np.polyfit(x[middle],mixer[middle],1)
    if slope <= 0 or np.std(mixer[middle]-slope*x[middle]) > .07*np.std(y):
        raise ValueError("Check direct reference, phase or unrelated mixer signals")
    low, high = np.percentile(mixer-intercept,[.1,99.9]) / scale
    loss = 20*np.log10(np.std(y)/(slope*np.std(x)))
    return [path.name,hashlib.sha256(path.read_bytes()).hexdigest(),rate,lag,
            *[round(float(v),6) for v in (scale,slope,low,high,loss)]]


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('files', nargs='+', type=Path)
    parser.add_argument('--out', required=True, type=Path)
    args=parser.parse_args()
    if args.out.suffix.lower() != '.csv':
        parser.error('Provide a CSV output path')
    rows=[analyze(path) for path in args.files]
    if np.ptp([row[4] for row in rows]) > .05*np.mean([row[4] for row in rows]):
        raise ValueError("Reference level changed across the sweep")
    with args.out.open('w',newline='') as output:
        writer=csv.writer(output,lineterminator='\n')
        writer.writerow(['file','sha256','rate','lag_samples','source_peak','center_gain',
                         'negative_peak_ratio','positive_peak_ratio','compression_db'])
        writer.writerows(rows)
