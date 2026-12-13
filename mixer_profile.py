"""Build a new, independently checked mixer preset from 24 simultaneous tap takes."""
import argparse
import hashlib
import json
from pathlib import Path
import numpy as np
from pedalboard import load_plugin
from mixer_stacks import STACKS
from mixer_validation import capture, validate, read, transfer, compare_recording, MARKS


def settings(report):
    # Preserve the input level where the curve bends even if the recording
    # interface scaled the mixer output differently from the oscillator tap.
    scale = .8/report["settings"]["17"]["gain"]
    params = dict(mixer_negative_limit=round(-report["negative_limit"]*scale,3),
                  mixer_positive_limit=round(report["positive_limit"]*scale,3),
                  mixer_knee=round(report["knee_fraction"],3),
                  mixer_taper=round(report["taper"]["power_exponent"],2))
    for key,(lo,hi) in zip(params, ((.15,1.2),(.15,1.2),(.25,.95),(1.,4.))):
        if not lo <= params[key] <= hi:
            raise ValueError(f"{key} outside supported range")
    return params


def score(folder, report, params):
    # Re-evaluate held-out waveforms after reducing the fit to four host
    # parameters. No gain fitting to individual takes.
    full = report["settings"]["17"]["gain"]
    neg = params["mixer_negative_limit"]*full/.8
    pos = params["mixer_positive_limit"]*full/.8
    knee = params["mixer_knee"]
    curve = dict(report, negative_limit=-neg, positive_limit=pos, knee_fraction=knee)
    def gain(mark):
        return full*((int(mark)-7)/10)**params["mixer_taper"]
    errors = {}
    for group, marks in (("Check",MARKS), ("Between",("10","12","14","16"))):
        for key in marks:
            name = f"{group}-{key}"
            meta,x,y = read(folder/(name+".wav"))
            scale = meta[4]/report["direct_peak"]
            prediction = transfer(x*scale,gain(key),neg,pos,knee)
            errors[name] = float(np.std(prediction-y*scale)/np.std(y*scale))
    for name, pair in report["two_oscillators"].items():
        gains = [gain(pair[k]) for k in ("oscillator_1","oscillator_2")]
        errors[name] = compare_recording(folder/(name+".wav"),curve,gains)["relative_rms"]
    return errors


def stack_scores(folder, report, params):
    """Freeze the rounded controls and compare three competing signal paths."""
    full = report["settings"]["17"]["gain"]
    curve = (params["mixer_negative_limit"]*full/.8,
             params["mixer_positive_limit"]*full/.8, params["mixer_knee"])
    scores = {}
    seen = set()
    for name,marks in STACKS.items():
        path = folder/(name+".wav")
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        if digest in seen:
            raise ValueError("Duplicate stack take")
        seen.add(digest)
        audio = capture(path,report["sample_rate"],report["direct_peak"],
                        (220,337,271,407)[:len(marks)])
        actual = audio[-1]
        gains = full*((np.array(marks)-7)/10)**params["mixer_taper"]
        channels = audio[:-1]*gains[:,None]
        linear = channels.sum(axis=0)
        shared = transfer(linear,1.,*curve)
        separate = transfer(channels,1.,*curve).sum(axis=0)
        def error(y):
            return float(np.std(y-actual)/np.std(actual))
        scores[name] = dict(marks=marks,sha256=digest,shared=error(shared),
                            separate=error(separate),linear=error(linear))
    return scores


def build(folder, plugin, out, origin, stacks=False):
    report = validate(folder,taper=True)
    params = settings(report)
    errors = score(folder,report,params)
    if stacks or any((folder/(name+".wav")).exists() for name in STACKS):
        missing = [name for name in STACKS if not (folder/(name+".wav")).is_file()]
        if missing:
            raise ValueError("Incomplete mixer stack set, missing " + ", ".join(missing))
        report["stacks"] = stack_scores(folder,report,params)
        errors.update({name:result["shared"] for name,result in report["stacks"].items()})
    if not all(0 <= err <= .05 for err in errors.values()):
        failures = ", ".join(f"{name} {value:.2%}" for name,value in errors.items()
                             if not 0 <= value <= .05)
        raise ValueError("Rounded curve exceeds 5% RMS error on " + failures)
    p = load_plugin(str(plugin.resolve()))
    # A fresh synth already has exact unity gain. Pedalboard's text setter
    # rounds the skewed Drive range to 1.00253.
    p.mixer_curve = "Asymmetric"
    for name,value in params.items():
        if name not in p.parameters:
            raise ValueError("Use Bentriarch 0.54 or later")
        setattr(p,name,value)
    data = p.preset_data
    q = load_plugin(str(plugin.resolve()))
    q.preset_data = data
    if q.mixer_curve != "Asymmetric" or abs(q.drive-1.) > .0001 or any(
            abs(getattr(q,key)-value) > .0001 for key,value in params.items()):
        raise ValueError("Preset failed parameter recall")
    report.update(origin=origin, controls=params, rounded_relative_rms=errors)
    payload = json.dumps(report,indent=2,allow_nan=False)
    out.mkdir(parents=True,exist_ok=False)
    (out/"Mixer profile.json").write_text(payload+"\n")
    (out/"Mixer profile.vstpreset").write_bytes(data)
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("folder","plugin","out"):
        parser.add_argument(arg,type=Path)
    parser.add_argument("--origin",required=True,choices=("software","hardware"))
    parser.add_argument("--stacks",action="store_true",help="Require all six Trio and Quartet checks")
    args = parser.parse_args()
    result = build(**vars(args))
    print(result["controls"],"worst relative RMS",max(result["rounded_relative_rms"].values()))
