"""Compare a single held-out Mixer.mid take to a fresh VST3 render."""
import argparse
import io
import json
from pathlib import Path

import mido
import numpy as np
from pedalboard import load_plugin
from scipy.io import wavfile
from scipy.signal import resample_poly

from mixer_sweep import measure
from reference_abx import match, player, sha, write24


def prepare(rate, data, tones):
    rows = measure(rate, data, tones)
    if data.dtype.kind == "i":
        data = data.astype(float)/(np.iinfo(data.dtype).max+1)
    clips = []
    for at in (1,4,7):
        start = at*rate + 3*rate//10
        y = data[start:start+rate].astype(float)
        if rate == 96000:
            y = resample_poly(y,1,2,axis=0)
        fade = np.linspace(0,1,480)[:,None]
        y[:480] *= fade
        y[-480:] *= fade[::-1]
        clips.append(y)
    return np.array(rows).tolist(),np.stack(clips)


def render(bundle, rate, tones, level, model, stimulus, taper=None, controls=None):
    p = load_plugin(str(bundle.resolve()))
    settings = dict(voice_mode="Mono",wave="Triangle",cutoff=18000.,wide_filter=True,
                    key_tracking=0.,resonance=0.,spacing=0.,detune=0.,delay=0.,noise=0.,
                    amp_sustain=1.,osc_1_level=level,osc_2_level=level if tones>=2 else 0.,
                    osc_2_tune=700.,osc_3_level=0.,osc_4_level=0.,mixer_curve=model)
    if tones >= 3:
        settings.update(osc_2_tune=738.,osc_3_tune=361.,osc_3_level=level,
                        osc_4_tune=1065.,osc_4_level=level if tones == 4 else 0.)
    if controls is not None:
        if model != "Asymmetric" or taper is not None:
            raise ValueError("Use a profile with Asymmetric and omit --taper")
        for key,lo,hi in (("mixer_negative_limit",.15,1.2),("mixer_positive_limit",.15,1.2),
                          ("mixer_knee",.25,.95),("mixer_taper",1.,4.)):
            value = controls.get(key)
            if type(value) not in (int,float) or not lo <= value <= hi:
                raise ValueError(f"Invalid profile setting {key}")
            settings[key] = value
    if taper is not None:
        if model != "Asymmetric" or not 1 <= taper <= 4 or abs(taper-round(taper,2))>1e-6:
            raise ValueError("Taper requires Asymmetric and a value from 1.00 to 4.00 in steps of 0.01")
        settings["mixer_taper"] = taper
    for key,value in settings.items():
        if key.endswith("_tune"):
            # The host text path rounds 700 cents to 701 in Pedalboard 0.9.26.
            p.parameters[key].raw_value = (value+1200.)/2400.
        else:
            setattr(p,key,value)
    settings["drive"] = 1.
    for key,value in settings.items():
        actual = getattr(p,key)
        if isinstance(value,bool):
            if bool(actual) != value:
                raise ValueError(key)
        elif isinstance(value,str):
            if actual != value:
                raise ValueError(key)
        elif abs(float(actual)-value) > .001:
            raise ValueError(f"{key} requested {value}, got {actual}")
    events = []
    t = 0.
    for msg in mido.MidiFile(file=io.BytesIO(stimulus)):
        t += msg.time
        if not msg.is_meta:
            events.append((bytes(msg.bytes()),t))
    if events != [(bytes([s,57,v]),at+dt) for at in (1,4,7)
                  for dt,s,v in ((0,144,96),(1.5,128,0))]:
        raise ValueError("Expected the reference Mixer.mid notes")
    return p(events,duration=9.5,sample_rate=rate,buffer_size=127).T.copy(),settings


def build(path,bundle,output,tones,level,model,origin,taper=None,profile=None):
    if tones not in (1,2,3,4) or not 0 < level <= 1:
        raise ValueError("Choose 1 to 4 oscillators and a software level in (0,1]")
    source = path.read_bytes()
    rate,data = wavfile.read(io.BytesIO(source))
    before,a = prepare(rate,data,tones)
    midi = Path("build/Reference/Mixer.mid").read_bytes()
    raw = profile.read_bytes() if profile is not None else None
    controls = json.loads(raw)["controls"] if raw is not None else None
    if raw is not None and not isinstance(controls,dict):
        raise ValueError("Expected mixer profile controls")
    audio,settings = render(bundle,rate,tones,level,model,midi,taper,controls)
    after,b = prepare(rate,audio,tones)
    pairs,levels = match([a,b])
    page,key = player(pairs)
    columns = ["rms_dbfs","a_hz","twice_a_dbc","triple_a_dbc"]
    if tones==2:
        columns += ["b_hz","b_dbc","sum_dbc","difference_dbc"]
    if tones >= 3:
        for i in range(2,tones+1):
            columns.extend([f"osc{i}_hz",f"osc{i}_dbc"])
    report = dict(audioID=key,source_declaration=origin,reference_sha256=sha(source),
                  binary_sha256=sha((bundle/"Contents/MacOS/Bentriarch").read_bytes()),
                  stimulus_sha256=sha(midi),sample_rate=rate,playback_rate=48000,
                  requested_settings=settings,columns=columns,reference=before,
                  plugin=after,**levels)
    if raw is not None:
        report["profile_sha256"] = sha(raw)
    output.mkdir(parents=True,exist_ok=False)
    write24(output/"plugin.wav",audio,rate)
    (output/"report.json").write_text(json.dumps(report,indent=2,allow_nan=False)+"\n")
    (output/"listen.html").write_text(page)
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("recording",type=Path)
    parser.add_argument("plugin",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--tones",type=int,required=True,choices=[1,2,3,4])
    parser.add_argument("--level",type=float,required=True)
    parser.add_argument("--model",choices=["Symmetric","Asymmetric"],default="Asymmetric")
    parser.add_argument("--taper",type=float,help="Asymmetric level exponent from 1.00 to 4.00")
    parser.add_argument("--profile",type=Path,help="Mixer profile JSON from mixer_profile.py")
    parser.add_argument("--origin",choices=["software","hardware","unverified"],default="unverified")
    args = parser.parse_args()
    report = build(args.recording,args.plugin,args.output,args.tones,args.level,args.model,args.origin,args.taper,args.profile)
    print("Audio ID",report["audioID"],"source declaration",args.origin)
