"""Analyze line-output recordings of Reference/Mixer.mid at fixed gain."""
import argparse
import csv
import hashlib
from pathlib import Path

import numpy as np
from scipy.io import wavfile

marks = ("09", "11", "13", "15", "17")


def db(x):
    return 20 * np.log10(max(float(x), 1e-8))


def measure(rate, data, tones):
    if tones not in (1,2,3,4):
        raise ValueError("Expected one to four oscillators")
    if rate not in (48000, 96000) or data.ndim != 2 or data.shape[1] != 2:
        raise ValueError("Expected stereo 48 or 96 kHz WAV")
    if data.dtype.kind == "i":
        data = data.astype(float) / (np.iinfo(data.dtype).max + 1)
    elif data.dtype.kind != "f":
        raise ValueError("Expected signed PCM or floating point")
    if len(data) < 8.5 * rate or not np.isfinite(data).all() or np.max(abs(data)) >= .999:
        raise ValueError("Check length, clipping and finite samples")
    rows = []
    for start in (1, 4, 7):
        # Leave 300 ms for the attack and 200 ms before the gate closes.
        segment = data[rate*start + 3*rate//10:rate*start + 13*rate//10].astype(float)
        segment -= segment.mean(axis=0)
        rms = np.sqrt(np.mean(segment**2))
        if rms < 1e-5 or np.std(data[:rate//2]) > .1*rms:
            raise ValueError("Check leading silence, gain and MIDI alignment")
        if np.min(np.std(segment.reshape(4, -1, 2), axis=1)) < rms*.25:
            raise ValueError("Dropped channel or incomplete note")
        # Combine channel powers, preserving out-of-phase material.
        spectrum = np.mean(abs(np.fft.rfft(segment*np.hanning(rate)[:, None], axis=0))**2, axis=1)

        def peak(hz):
            lo = round(hz)-10
            k = lo + np.argmax(spectrum[lo:lo+21])
            a, b, c = np.log(spectrum[k-1:k+2]+1e-30)
            return k + np.clip(.5*(a-c)/min(a-2*b+c, -1e-12), -.5, .5)

        def energy(hz):
            k = round(hz)
            return np.sqrt(np.sum(spectrum[k-5:k+6]))

        f = peak(220)
        g = peak(330)
        base = energy(f)
        if abs(f-220)>6 or base < .3*np.sqrt(spectrum.sum()):
            raise ValueError("A3 missing or out of tune")
        if tones >= 3:
            row = [db(rms),f,db(energy(2*f)/base),db(energy(3*f)/base)]
            for nominal in (337,271,407):
                hz = peak(nominal)
                # 2*337 - 271 produces a real 403 Hz intermodulation tone.
                # Inspect the fourth oscillator's own band, even when it is absent.
                if nominal == 407:
                    relative = db(np.sqrt(spectrum[405:410].sum())/base)
                else:
                    relative = db(energy(hz)/base)
                if nominal == 407 and tones == 3:
                    if relative > -20:
                        raise ValueError("Unexpected fourth oscillator")
                    continue
                if abs(hz-nominal)>3 or not -12 < relative < 12:
                    raise ValueError(f"Check stack tuning and level near {nominal} Hz")
                row.extend([hz,relative])
            rows.append(row)
            continue
        second = db(energy(g)/base)
        if (tones == 2 and (abs(g-330)>8 or not -16 < second < 16)) or (tones == 1 and second > -25):
            raise ValueError("Check oscillator count and fifth tuning")
        rows.append([db(rms), f, db(energy(2*f)/base), db(energy(3*f)/base),
                     *([g, second, db(energy(f+g)/base), db(energy(g-f)/base)] if tones==2 else [])])
    if np.ptp(np.array(rows)[:, 0]) > 1:
        raise ValueError("Three repeats differ by more than 1 dB")
    return rows


def analyze(folder, output):
    results = []
    rates = set()
    for tones in (1, 2):
        for mark in marks:
            path = folder / f"Mixer-{tones}-{mark}.wav"
            rate, data = wavfile.read(path)
            rates.add(rate)
            rows = measure(rate, data, tones)
            digest = hashlib.sha256(path.read_bytes()).hexdigest()
            if mark == marks[0]:
                baseline = np.median(np.array(rows)[:, 0])
            for take, row in enumerate(rows, 1):
                fields = [round(float(v), 4) for v in [row[0]-baseline, *row]]
                results.append([path.name, digest, rate, take, *fields, *([""]*(9-len(fields)))])
    if len(rates) != 1:
        raise ValueError("Use one sample rate across the sweep")
    with output.open("w", newline="") as file:
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow("file sha256 rate take relative_db rms_dbfs a_hz twice_a_dbc triple_a_dbc b_hz b_dbc sum_dbc difference_dbc".split())
        writer.writerows(results)
    return results


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    if args.output.suffix.lower() != ".csv":
        parser.error("Supply a CSV output")
    print(len(analyze(args.folder, args.output)), "notes measured")
