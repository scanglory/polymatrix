"""Test the fitted transfer on independent single, pair and crossed VST3 settings."""
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import numpy as np
from scipy.io import wavfile
from mixer_validation import MARKS, validate, capture, compare_recording


def rejected(action, reason):
    try:
        action()
    except ValueError as error:
        assert reason in str(error), str(error)
    else:
        raise AssertionError(reason)


def run(rate):
    folder = Path("build/mixer-taps")/str(rate)
    report = validate(folder,taper=True)
    assert report["sample_rate"] == rate
    assert abs(report["negative_limit"]+.40)<.005
    assert abs(report["positive_limit"]-.90)<.01
    assert abs(report["knee_fraction"]-.72)<.002
    gain = report["settings"]
    for i,mark in enumerate(MARKS,1):
        assert abs(gain[mark]["gain"] - .8*(i/5)**3) < .001
        assert gain[mark]["check_relative_rms"] < .002
    taper = report["taper"]
    assert abs(taper["power_exponent"]-3) < .005
    middle = list(taper["between"].values())
    pairs = report["two_oscillators"]
    assert len(pairs)==10 and len(middle)==4
    worst = max(row["relative_rms"] for row in pairs.values())
    assert worst < .002 and pairs["Pair-17"]["linear_relative_rms"] > .4
    assert max(abs(row["level_error_db"]) for row in pairs.values()) < .01
    assert max(row["power"]["relative_rms"] for row in middle) < .001
    assert min(row["piecewise_linear"]["relative_rms"] for row in middle) > .02
    report["source"] = "Bentriarch VST3 software control"
    report["oscillator_alignment_delay_frames"] = 27.125
    (folder/"validation.json").write_text(json.dumps(report,indent=2,allow_nan=False)+"\n")
    print(rate,"Hz 24 software captures. Fitted exponent",round(taper["power_exponent"],6),
          "worst relative RMS pair",round(worst,6),"intermediate",
          round(max(row["power"]["relative_rms"] for row in middle),6),"PASS")
    for name,entry in pairs.items():
        print(name,"relative RMS",round(entry["relative_rms"],6),
              "linear",round(entry["linear_relative_rms"],6),
              "level error dB",round(entry["level_error_db"],5))

    full = pairs["Pair-17"]
    models = full["models"]
    assert full["frequencies_hz"] == [220,337]
    assert models["shared"]["shape_relative_rms"] < .002
    assert min(models[k]["shape_relative_rms"] for k in ("separate","linear")) > .25
    for key, measured in full["measured_bands"].items():
        assert -19 < measured < -16
        assert abs(models["shared"]["bands"][key]-measured)<.05
        assert models["separate"]["bands"][key]<-70
    print(rate,"Hz Pair-17 shape error", {k:round(v["shape_relative_rms"],6)
          for k,v in models.items()}, "measured products dB",full["measured_bands"])

    with TemporaryDirectory() as tmp:
        test = Path(tmp)
        for path in folder.glob("*.wav"):
            (test/path.name).symlink_to(path.resolve())
        file = test/"Pair-17.wav"
        _,x = wavfile.read(file)
        file.unlink()
        for bad,reason in ((x[:,[1,0,2]],"triangle"),(x[:,:2],"aligned"),
                           (x*[1,.8,1],"reference level"),(x*[1,1,0],"silent"),
                           (x*100,"clipped")):
            wavfile.write(file,rate,bad)
            rejected(lambda: capture(file,rate,report["direct_peak"]),reason)
        # A gain error on the mixed output should be measured, never fitted away.
        wavfile.write(file,rate,x*[1,1,.8])
        altered = validate(test,taper=True)
        assert altered["settings"]==gain and altered["taper"]==taper
        assert altered["two_oscillators"]["Pair-17"]["relative_rms"] > .24
        scaled = altered["two_oscillators"]["Pair-17"]["models"]["shared"]
        original = models["shared"]
        assert abs(scaled["shape_relative_rms"]-original["shape_relative_rms"])<1e-7
        assert abs(scaled["projected_gain_db"]-original["projected_gain_db"]-20*np.log10(.8))<1e-6
        high = (gain["17"]["gain"],)*2
        wavfile.write(file,rate,x*[1,1,-1])
        inverted = compare_recording(file,report,high)["models"]["shared"]
        assert inverted["projected_gain_db"] is None and inverted["shape_relative_rms"]==1
        # Simulate both competing topologies, including a recording gain error.
        peak = report["direct_peak"]
        a,b,_ = capture(folder/file.name,rate,peak)
        def clip(z):
            limit = np.where(z<0,.4,.9)
            return np.where(abs(z)<.72*limit,z,np.sign(z)*limit*(
                .72+.28*np.tanh((abs(z)/limit-.72)/.28)))
        for name,mix in (("separate",clip(.8*a)+clip(.8*b)),("linear",.8*(a+b))):
            wavfile.write(file,rate,peak*np.column_stack((a,b,.65*mix)))
            scores = compare_recording(file,report,high)["models"]
            assert scores[name]["relative_rms"] > .5
            assert scores[name]["shape_relative_rms"] < .003
            assert min(v["shape_relative_rms"] for k,v in scores.items() if k!=name)>.1
        print(rate,"Hz separate saturation and linear controls distinguished despite gain error, polarity checked PASS")
        # Reversing which knob is up must fail the actual waveform prediction.
        swapped = compare_recording(test/"Cross-09.wav",report,
                                    (gain["17"]["gain"],gain["09"]["gain"]))
        assert swapped["relative_rms"]>1
        file.write_bytes((test/"Pair-15.wav").read_bytes())
        rejected(lambda: validate(test),"independent takes")
        print(rate,"Hz rejected invalid and duplicate inputs, detected wrong gain and swap PASS")


for rate in (48000,96000):
    run(rate)
