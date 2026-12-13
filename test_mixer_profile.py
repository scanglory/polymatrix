"""Exercise the calibration path using known off-default VST3 tap renders."""
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
from prepare_mixer_taps import prepare
from mixer_profile import build, settings, score
import mixer_abx
import numpy as np

for rate in (48000,96000):
    folder = Path("build/curve-taps")/str(rate)
    prepare(folder,rate,stacks=True)
    with TemporaryDirectory() as tmp:
        report = build(folder,Path(sys.argv[1]),Path(tmp)/"profile","software",stacks=True)
        profile = Path(tmp)/"profile/Mixer profile.json"
        midi = Path("build/Reference/Mixer.mid").read_bytes()
        bundle = Path(sys.argv[1])
        audio,_ = mixer_abx.render(bundle,rate,2,.8,"Asymmetric",midi,1.12)
        path = Path(tmp)/"software.wav"
        mixer_abx.write24(path,audio,rate)
        trial = mixer_abx.build(path,bundle,Path(tmp)/"blind",2,.8,"Asymmetric","software",profile=profile)
        assert trial["profile_sha256"] == mixer_abx.sha(profile.read_bytes())
        assert (Path(tmp)/"blind/listen.html").read_text().count(trial["audioID"]) == 1
        assert np.max(np.abs(np.array(trial["reference"])[:,2]-np.array(trial["plugin"])[:,2])) > .1
    params = report["controls"]
    expected = dict(mixer_negative_limit=.29,mixer_positive_limit=.61,mixer_taper=1.12,mixer_knee=.58)
    for name,target in expected.items():
        assert abs(params[name]-target)<.008,(name,params)
    errors = report["rounded_relative_rms"]
    assert len(errors)==25 and max(errors.values()) < .004
    for name,values in report["stacks"].items():
        assert values["shared"] < .004 and min(values["separate"],values["linear"]) > .2
        print(rate,name,"relative RMS shared, separate, linear",
              *[round(values[key],6) for key in ("shared","separate","linear")],flush=True)
    wrong = score(folder,report,dict(expected,mixer_positive_limit=.9,mixer_negative_limit=.4,mixer_knee=.72))
    assert max(wrong.values())>.1
    try:
        settings(dict(report,negative_limit=-10))
    except ValueError:
        pass
    else:
        raise AssertionError("Out-of-range curve accepted")
    print(rate,"Hz 30 software takes, preset recall",params,"worst held-out relative RMS",
          max(errors.values()),"default limits and knee",max(wrong.values()),flush=True)
