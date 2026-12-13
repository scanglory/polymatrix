"""Estimate the taper from actual VST3 output, then predict unseen takes."""
import json
from pathlib import Path
from mixer_validation import validate, MARKS
from prepare_mixer_taps import prepare

for rate in (48000,96000):
    folder = Path("build/early-taps")/str(rate)
    prepare(folder,rate)
    report = validate(folder,taper=True)
    power = report["taper"]["power_exponent"]
    settings = report["settings"]
    middle = report["taper"]["between"]
    pairs = report["two_oscillators"]
    assert len(settings)==5 and len(middle)==4 and len(pairs)==10
    assert abs(power-1.12)<.005 and abs(report["knee_fraction"]-.72)<.005
    for i,mark in enumerate(MARKS,1):
        assert abs(settings[mark]["gain"]-.8*(i/5)**1.12)<.001
    errors = [max(v["check_relative_rms"] for v in settings.values()),
              max(v["power"]["relative_rms"] for v in middle.values()),
              max(v["relative_rms"] for v in pairs.values())]
    print(rate,"Hz 24 software captures, recovered taper",round(power,6),
          "worst relative RMS check, intermediate and pair",errors,flush=True)
    assert max(errors)<.002
    report["source"]="Bentriarch VST3 early taper software control"
    (folder/"validation.json").write_text(json.dumps(report,indent=2,allow_nan=False)+"\n")
