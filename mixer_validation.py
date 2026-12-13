"""Predict independent three-channel mixer captures using the single-oscillator fit."""
import argparse
import hashlib
import json
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from fit_mixer import fit, MARKS, read, transfer


def capture(path, rate, scale, frequencies=(220,337)):
    channels = len(frequencies) + 1
    sr, x = wavfile.read(path)
    if sr != rate or x.ndim != 2 or x.shape[1] != channels or len(x) < rate:
        raise ValueError(f"{path.name}: expected {channels-1} aligned oscillator outputs followed by mixer")
    if x.dtype.kind == "i":
        x = x.astype(float)/(np.iinfo(x.dtype).max+1)
    if x.dtype.kind != "f" or not np.isfinite(x).all() or abs(x).max() >= .999:
        raise ValueError(f"{path.name}: clipped or invalid audio")
    start = (len(x)-sr)//2
    data = x[start:start+sr].astype(float)
    data -= data.mean(axis=0)
    level = np.std(data.reshape(10,-1,channels),axis=1)
    if level.min() < .0001 or np.max(np.ptp(level,axis=0)/level.mean(axis=0)) > .15:
        raise ValueError(f"{path.name}: silent or unstable channel")
    for channel, expected in enumerate(frequencies):
        source = data[:,channel]
        peak = np.percentile(abs(source),99.9)
        spectrum = abs(np.fft.rfft(source*np.hanning(sr)))
        if abs(peak/scale-1) > .05:
            raise ValueError(f"{path.name}: oscillator reference level changed")
        if abs(np.argmax(spectrum)-expected) > 3 or not .54 < np.std(source)/peak < .62:
            raise ValueError(f"{path.name}: expected {expected} Hz triangle on channel {channel+1}")
    return (data/scale).T


def tone_bands(signal, frequencies, window):
    # One second gives 1 Hz bins. Measure the two mixing products relative
    # to both fundamentals together. These are diagnostics, not a noise test.
    power = abs(np.fft.rfft(signal*window))**2
    def band(f):
        return power[f-4:f+5].sum()
    a, b = frequencies
    reference = band(a)+band(b)
    if reference <= 0:
        return None
    def db(f):
        return float(10*np.log10(max(1e-16,band(f)/reference)))
    return dict(difference_db=db(b-a), sum_db=db(a+b))


def compare_recording(path, report, gains):
    x, y, actual = capture(path, report["sample_rate"], report["direct_peak"])
    linear = gains[0]*x + gains[1]*y
    curve = (-report["negative_limit"],report["positive_limit"],report["knee_fraction"])
    shared = transfer(linear, 1., *curve)
    separate = transfer(x,gains[0],*curve)+transfer(y,gains[1],*curve)
    window = np.hanning(len(x))
    frequencies = [int(np.argmax(abs(np.fft.rfft(v*window)))) for v in (x,y)]
    rms = np.std(actual)

    def score(model):
        model = model-model.mean()
        residual = model-actual
        # The projection only diagnoses level mismatch. Never use it to
        # correct the primary score or reward inverted polarity.
        scale = np.mean(model*actual)/np.mean(model**2)
        return dict(relative_rms=float(np.std(residual)/rms),
                    level_error_db=float(20*np.log10(np.std(model)/rms)),
                    peak_residual=float(np.max(abs(residual))),
                    projected_gain_db=float(20*np.log10(scale)) if scale>0 else None,
                    shape_relative_rms=float(np.std(actual-max(scale,0)*model)/rms),
                    bands=tone_bands(model,frequencies,window))

    models = dict(shared=score(shared), separate=score(separate), linear=score(linear))
    # Preserve original fields for previous consumers.
    return dict(relative_rms=models["shared"]["relative_rms"],
                linear_relative_rms=models["linear"]["relative_rms"],
                level_error_db=models["shared"]["level_error_db"],
                peak_residual=models["shared"]["peak_residual"],
                frequencies_hz=frequencies, measured_bands=tone_bands(actual,frequencies,window),
                models=models, sha256=hashlib.sha256(path.read_bytes()).hexdigest())


def validate_taper(folder, report, seen):
    # Assume uniform clock positions from 7 to 17. Force g(1) to the last
    # measured setting, and estimate the exponent in log gain at the other four.
    gains = np.array([report["settings"][key]["gain"] for key in MARKS])
    position = np.array([(int(key)-7)/10 for key in MARKS])
    log_x = np.log(position)
    exponent = float(np.dot(log_x, np.log(gains/gains[-1])) / np.dot(log_x,log_x))
    results = {}
    for key in ("10","12","14","16"):
        meta, x, y = read(folder/f"Between-{key}.wav")
        if meta[1] in seen:
            raise ValueError("Duplicate intermediate recording")
        seen.add(meta[1])
        if meta[2] != report["sample_rate"] or abs(meta[4]/report["direct_peak"]-1) > .05:
            raise ValueError("Intermediate reference rate or level changed")
        # Keep the relative amplitude of the direct input with respect to the
        # training take even if oscillator amplitudes differ slightly.
        scale = meta[4]/report["direct_peak"]
        x, y = x*scale, y*scale
        fraction = (int(key)-7)/10
        predictions = {"power":gains[-1]*fraction**exponent,
                       "piecewise_linear":np.interp(fraction,position,gains)}
        result = {"sha256":meta[1], "measured_center_gain":meta[5]}
        for name,gain in predictions.items():
            pred = transfer(x,gain,-report["negative_limit"],
                            report["positive_limit"],report["knee_fraction"])
            result[name] = dict(gain=float(gain),
                                relative_rms=float(np.std(pred-y)/np.std(y)),
                                level_error_db=float(20*np.log10(np.std(pred)/np.std(y))))
        results[key] = result
    return dict(power_exponent=exponent, between=results)


def validate(folder, *, taper=False):
    report = fit(folder)
    settings = report["settings"]
    seen = {s[key] for s in settings.values() for key in ("fit_sha256","check_sha256")}
    results = {}
    for group, order in (("Pair", MARKS), ("Cross", MARKS[::-1])):
        for a,b in zip(MARKS,order):
            path = folder/f"{group}-{a}.wav"
            entry = compare_recording(path, report, (settings[a]["gain"],settings[b]["gain"]))
            if entry["sha256"] in seen:
                raise ValueError("Use independent takes for every combination")
            seen.add(entry["sha256"])
            results[path.stem] = dict(oscillator_1=a, oscillator_2=b, **entry)
    report["two_oscillators"] = results
    if taper:
        report["taper"] = validate_taper(folder, report, seen)
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--taper",action="store_true",help="Check held-out Between takes")
    args = parser.parse_args()
    print(json.dumps(validate(args.folder,taper=args.taper),indent=2,allow_nan=False))
