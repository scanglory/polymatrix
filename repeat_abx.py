"""Compare two repeat passes and a held-out pass against stock and tuned VST3."""
import argparse
import json
import secrets
import wave
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile

import numpy as np
from reference_abx import match, player, prepare, render, sha, stimulus, write24

GUIDE = """Bentriarch | Repeat listening session

Extract all files. Work through the numbered pages once in order on the same
headphones or monitors. Keep the volume fixed and comfortable. Take breaks
between pages. Each page has 12 trials. Replay freely within a trial.
A and B can swap on every trial. X repeats one of them exactly.
Save each JSON record before closing its page. Keep every result, including
scores near chance. Write down your listening setup and what you noticed
before reading the comparison key. Do not inspect the page source.

No data leaves your computer. A high score means you could distinguish those
recordings. A low score cannot prove that two instruments sound the same.
"""


def median_pitch(info):
    return float(np.median([t["cents_from_a3"] for t in info["takes"]]))


def build(paths, plugin, shape, output, origin):
    if len(paths) != 3 or origin not in ("software","hardware"):
        raise ValueError("Declare the origin and supply three separate passes")
    refs = []
    note_ids = set()
    for path in paths:
        with wave.open(str(path),"rb") as f:
            if f.getsampwidth()!=3 or f.getnframes()!=10*f.getframerate():
                raise ValueError("Each pass must be ten seconds of stereo PCM24")
        info, audio = prepare(path)
        if refs and info["rate"]!=refs[0][0]["rate"]:
            raise ValueError("Use the same sample rate throughout")
        # Ignore file headers, silence outside the note and sub-LSB differences.
        ids = {sha(np.rint(x*32767).astype("<i2").tobytes()) for x in audio}
        if note_ids.intersection(ids):
            raise ValueError("Reused note audio across passes")
        note_ids.update(ids)
        refs.append((info,audio))
    medians = [median_pitch(info) for info,_ in refs]
    if np.ptp([t["rms_dbfs"] for info,_ in refs for t in info["takes"]]) > 1:
        raise ValueError("Check recording gain across passes")
    rate = refs[0][0]["rate"]
    reports = {}
    with TemporaryDirectory() as tmp:
        def synth(name, cents):
            data, settings = render(plugin,shape,rate,fine_cents=cents)
            path = Path(tmp)/(name+".wav")
            write24(path,data,rate)
            info,audio = prepare(path)
            reports[name] = dict(measurements=info,settings=settings,
                                 calibration_error_cents=round(median_pitch(info)-medians[0],4),
                                 held_out_error_cents=round(median_pitch(info)-medians[2],4))
            return info,audio

        stock,b = synth("stock",None)
        # Only the first recording sets the correction. Never optimize on C.
        correction = round(medians[0]-median_pitch(stock),2)
        comparisons = [("repeat_A_B",refs[0][1],refs[1][1]),
                       ("held_out_C_stock",refs[2][1],b)]
        if correction:
            tuned_info,tuned = synth("tuned",correction)
            # A float smoothing step can settle just short of the target.
            # Measure the output and allow one correction using A alone.
            residual = medians[0]-median_pitch(tuned_info)
            refined = round(correction+residual,2)
            if refined != correction and refined:
                check,trial = synth("refinement",refined)
                if abs(median_pitch(check)-medians[0]) < abs(residual):
                    tuned,correction = trial,refined
                    reports["initial"] = reports["tuned"]
                    reports["tuned"] = reports.pop("refinement")
            if abs(reports["tuned"]["calibration_error_cents"]) >= abs(reports["stock"]["calibration_error_cents"]):
                correction = 0.
                reports["unused"] = reports.pop("tuned")
            else:
                comparisons.append(("held_out_C_tuned",refs[2][1],tuned))
        secrets.SystemRandom().shuffle(comparisons)
        report = dict(origin=origin, shape=shape, rate=rate,
                      reference_passes=[info for info,_ in refs],
                      pass_medians_cents=medians, correction_cents=correction,
                      binary_sha256=sha((plugin/"Contents/MacOS/Bentriarch").read_bytes()),
                      stimulus_sha256=sha(stimulus()), renders=reports, sessions={})
        archive = Path(tmp)/"Listen.zip"
        with ZipFile(archive,"w",ZIP_DEFLATED) as z:
            z.writestr("Read me.txt",GUIDE+"\nDeclared reference source: "+origin+".\n")
            for index,(label,first,second) in enumerate(comparisons,1):
                pairs,levels = match((first,second))
                page,key = player(pairs)
                if key in report["sessions"]:
                    raise ValueError("Duplicate listening session")
                filename = f"{index:02}.html"
                report["sessions"][key] = dict(file=filename,comparison=label,
                                                page_sha256=sha(page.encode()),**levels)
                z.writestr(filename,page)
        payload = json.dumps(report,indent=2,allow_nan=False)
        output.mkdir(parents=True,exist_ok=False)
        (output/"Listen.zip").write_bytes(archive.read_bytes())
        (output/"Private.json").write_text(payload+"\n")
    return report


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths",nargs=3,type=Path,metavar="WAV")
    parser.add_argument("plugin",type=Path)
    parser.add_argument("shape",choices=("Saw","Square","Triangle","Pulse"))
    parser.add_argument("output",type=Path)
    parser.add_argument("--origin",choices=("software","hardware"),required=True)
    result=build(**vars(parser.parse_args()))
    print(len(result["sessions"]),"blind pages ready. Keep Private.json separate.")
