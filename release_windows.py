"""Measure real or simulated gate tails in the solo passes from Reference MIDI."""
import argparse
import csv
from pathlib import Path

import numpy as np
from scipy.io import wavfile
from voice_capture import CASES, case_options, selected_cases


def tail(rate, x, at):
    # Use a local reference so input gains and oscillator levels may differ.
    quiet = x[round(.1*rate):round(.8*rate)]
    baseline = x[round((at-.16)*rate):round((at-.04)*rate)]
    noise = np.std(quiet)
    signal = np.std(baseline)
    if signal < max(1e-4, 10*noise):
        return "no clear prior note", None
    width = round(.016*rate)
    start = round((at-.03)*rate)
    end = round((at+.32)*rate)
    samples = x[start-width:end]-np.mean(quiet)
    if len(samples) != end-start+width:
        raise ValueError("Short capture at release")
    energy = np.concatenate(([0.], np.cumsum(samples**2)))
    low = ((energy[width:]-energy[:-width])/width) < (.5*signal)**2
    # Require at least 20 ms below half amplitude to reject a brief dip.
    counts = np.concatenate(([0], np.cumsum(low)))
    hold = round(.02*rate)
    matches = np.flatnonzero(counts[hold:]-counts[:-hold] == hold)
    if not matches.size:
        return "still sounding", None
    ms = ((start + matches[0] - width/2)/rate-at)*1000
    if ms < -15:
        return "early drop", round(ms, 3)
    if not np.all(low[matches[0]:]):
        return "level recovered", round(ms, 3)
    return "released", round(ms, 3)


def analyze(folder, out, cases=CASES):
    results = []
    for case, (_, _, _, _, _, targets) in cases.items():
        for i in range(4):
            path = folder/f"{case}-{i+1}.wav"
            rate, x = wavfile.read(path)
            if rate not in (44100, 48000, 96000) or x.ndim != 1 or x.dtype.kind not in "if":
                raise ValueError(f"Invalid solo format {path}")
            if x.dtype.kind == "i":
                x = x.astype(float)/(np.iinfo(x.dtype).max+1)
            x = x.astype(float)
            if not np.isfinite(x).all() or np.max(abs(x)) >= .999:
                raise ValueError(f"Overload or nonfinite input {path}")
            for (_, prior), (at, after) in zip(targets, targets[1:]):
                if prior[i] != "-" and after[i] == "-":
                    status, ms = tail(rate, x, at)
                    results.append([case, i+1, at, prior[i], after, status, ms])
    with out.open("w", newline="") as dest:
        writer = csv.writer(dest, lineterminator="\n")
        writer.writerow("case oscillator event_s previous_key expected_voices status half_rms_ms".split())
        writer.writerows(results)
    return results


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--check", action="store_true", help="Fail on missing or ambiguous software releases")
    case_options(parser)
    args = parser.parse_args()
    if args.output.suffix.lower() != ".csv":
        parser.error("Supply a CSV output")
    rows = analyze(args.folder, args.output, selected_cases(args))
    print(len(rows), "expected closures,", sum(r[-2] == "released" for r in rows), "observed")
    if args.check and any(r[-2] != "released" for r in rows):
        raise SystemExit("Unexpected software release")
