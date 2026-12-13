"""Identify a candidate assignment behavior from one octave-separated mono take."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from voice_probe import BASE, HOLDOUT, NOTES, targets


def spectra(x, rate, at):
    part = x[round(rate*(at+.17)):round(rate*(at+.46))]
    window = np.hanning(len(part))
    size = 2**int(np.ceil(np.log2(rate*2)))
    spectrum = abs(np.fft.rfft((part-part.mean())*window,size))*2/window.sum()
    peaks = []
    for base in (BASE-12, BASE, BASE+12, BASE+24):
        lo,hi = np.rint(440*size/rate*2**((base+np.array([-.65,5.65])-69)/12)).astype(int)
        band = spectrum[lo:hi]
        i = int(np.argmax(band))
        freq = (i+lo)*rate/size
        # Exclude the main lobe when looking for a competing pitch.
        radius = round(7*size/rate)
        competing = np.max(band[np.abs(np.arange(len(band))-i)>radius])
        peaks.append((69+12*np.log2(freq/440)-base,band[i],competing))
    return np.array(peaks)


def identify(mode, rate, data):
    profiles = targets(mode)
    times = sorted(next(iter(profiles.values())))
    if rate not in (44100,48000,96000) or data.ndim != 1 or data.dtype.kind not in "if":
        raise ValueError("Expected mono PCM or float at 44.1, 48 or 96 kHz")
    x = data.astype(float)
    if data.dtype.kind == "i":
        x /= np.iinfo(data.dtype).max+1
    if len(x) < round(rate*(times[-1]+.9)) or not np.isfinite(x).all() or np.max(abs(x)) >= .999:
        raise ValueError("Short, nonfinite or clipped recording")
    # Every supported policy has the same assignment at this chord.
    anchor, offsets = (1.5,[0,0,1,1]) if mode=="Duo" else (2.5,[0,1,2,3])
    points = {at:spectra(x,rate,at) for at in times}
    ref = points[anchor]
    shift = 0
    if mode == "Rotation":
        # A continuously rotating unit can start on any oscillator. Infer
        # that phase from the first complete chord, before selecting a policy.
        phases = [k for k in range(4)
                  if np.max(abs(ref[:,0]-np.roll(offsets,k))) <= .30]
        if len(phases) != 1:
            raise ValueError("Unresolved starting oscillator")
        shift = phases[0]
        offsets = np.roll(offsets,shift)
        for name,words in profiles.items():
            if name.startswith("Rotate"):
                profiles[name] = {t:w[-shift:]+w[:-shift] for t,w in words.items()}
    tuning = ref[:,0]-offsets
    quiet = np.std(x[round(.1*rate):round(.85*rate)])
    if (np.max(abs(tuning)) > .30 or np.min(ref[:,1]) < max(.0005,15*quiet)
            or np.max(ref[:,2]/ref[:,1]) > .25 or np.ptp(ref[:,1]) > 3*np.min(ref[:,1])):
        raise ValueError("Check oscillator ranges, tuning, level, noise and calibration chord")
    observed,rows = {},[]
    for at in times:
        word = ""
        for osc,(pitch,amp,second) in enumerate(points[at]):
            relative = amp/ref[osc,1]
            key = pitch-tuning[osc]
            if relative < .12:
                symbol = "-"
            elif (10**(-4/20) <= relative <= 10**(4/20) and second < .3*amp
                  and abs(round(key)-key) <= .28 and 0 <= round(key) <= 5):
                symbol = chr(65+round(key))
            else:
                symbol = "?"
            word += symbol
            rows.append([at,osc+1,symbol,round(float(relative),5),
                         round(float(second/ref[osc,1]),5),
                         round(float(100*(key-round(key))),2) if relative>=.12 else ""])
        observed[at] = word

    def differences(profile, holdout):
        return [{"event_s":at,"expected":expected,"observed":observed[at]}
                for at,expected in profiles[profile].items()
                if (at >= HOLDOUT[mode]) == holdout and observed[at] != expected]

    # No best-fit fallback. An ambiguous or inconsistent take stays unresolved.
    conflicts = {name:differences(name,False) for name in profiles}
    fits = [name for name,errors in conflicts.items() if not errors]
    candidate = fits[0] if len(fits)==1 else None
    test = differences(candidate,True) if candidate else None
    return {"mode":mode,"inferred":candidate,"initial_rotation":shift,"holdout_starts_s":HOLDOUT[mode],
            "confirmed_on_holdout":test == [],"holdout_conflicts":test,
            "training_conflicts":conflicts,"tuning_cents":np.round(tuning*100,2).tolist(),
            "ambiguous_windows":sum(r[2]=="?" for r in rows)},rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode",choices=tuple(NOTES))
    parser.add_argument("wav",type=Path)
    parser.add_argument("output",type=Path,help="New directory for the report")
    args = parser.parse_args()
    try:
        report,rows = identify(args.mode,*wavfile.read(args.wav))
    except ValueError as exc:
        parser.error(str(exc))
    report["source_sha256"] = hashlib.sha256(args.wav.read_bytes()).hexdigest()
    args.output.mkdir(parents=True,exist_ok=False)
    (args.output/"result.json").write_text(json.dumps(report,indent=2)+"\n")
    with (args.output/"windows.csv").open("w",newline="") as f:
        writer=csv.writer(f,lineterminator="\n")
        writer.writerow(["event_s","oscillator","observed","relative_peak","relative_competitor","detune_cents"])
        writer.writerows(rows)
    print("Candidate", report["inferred"], "held-out double steal", report["confirmed_on_holdout"])
    return 0 if report["confirmed_on_holdout"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
