"""Build a matched double-steal listening test after identifying a voice policy."""
import argparse
import hashlib
import json
from pathlib import Path

import mido
import numpy as np
from pedalboard import load_plugin
from scipy.io import wavfile
from scipy.signal import resample_poly

from blind_test import player
from identify_voices import identify
from rack_compare import compare
from voice_probe import FEET, HOLDOUT, NOTES, PROFILES, midi_notes


def render(plugin,mode,profile,rate,block=127,variation=False,rotation=0):
    events,t = [],0.
    for msg in mido.MidiFile(f"build/Reference/Probe-{mode}.mid"):
        t += msg.time
        if not msg.is_meta:
            events.append((bytes(msg.bytes()),t))
    expected = sorted((tick/960,status,note,vel) for note,a,b in midi_notes(mode)
                      for tick,status,vel in ((a,144,96),(b,128,0)))
    if [(round(at,6),*msg) for msg,at in events]!=expected or t!=expected[-1][0]+1:
        raise ValueError("Probe MIDI differs from the documented stimulus")
    p = load_plugin(str(plugin.resolve()))
    paired = profile in PROFILES[2:]
    settings = dict(voice_mode="Duo" if mode=="Duo" else "Four notes",
                    voice_allocation="Reset" if paired else profile,
                    paraphonic_unison=profile if paired else "Use Flow allocation",
                    wave="Triangle",detune=0.,amp_sustain=1.,attack=2.,release=20.,
                    cutoff=16000.,resonance=0.,spacing=0.,key_tracking=0.,
                    delay=0.,noise=0.,glide=0.,mixer_gate_hold=0.)
    for n,feet in enumerate(FEET,1):
        settings[f"osc_{n}_range"] = f"{feet} ft"
        settings[f"osc_{n}_level"] = .3
    if variation:
        settings.update(osc_2_tune=8.,osc_3_tune=-6.,osc_4_tune=5.,oscillator_drift=1.)
    for name,value in settings.items():
        setattr(p,name,value)
        actual = getattr(p,name)
        tolerance = .05 if name in ("attack","release") else .001
        matches = actual == value if isinstance(value,str) else np.isclose(value,actual,atol=tolerance)
        if not matches:
            raise ValueError(f"Unexpected {name} setting {actual}")
    if rotation:
        if mode != "Rotation" or not profile.startswith("Rotate") or rotation not in (1,2,3):
            raise ValueError("Unexpected rotation")
        # Advance the allocator in the same process call. The one-second
        # lead-in after these isolated notes lets the VCA return to silence.
        pre = [(bytes([status,60,vel]),i*.25+dt) for i in range(rotation)
               for status,vel,dt in ((144,96,0.),(128,0,.10))]
        events = pre + [(msg,at+1) for msg,at in events]
    skip = int(bool(rotation))
    return p(events,duration=t+skip,sample_rate=rate,buffer_size=block)[0,skip*rate:],settings


def excerpt(x,rate,at):
    start = round(rate*(at-.05))
    baseline = np.std(x[start:start+round(rate*.025)])
    level = np.std(x[round(rate*(at+.08)):round(rate*(at+.32))])
    if baseline > level*.05 or level < .0001:
        raise ValueError("Check pre-roll and onset level")
    hits = np.flatnonzero(abs(x[start:start+round(.1*rate)]) > max(.2*level,8*baseline))
    if not len(hits) or abs(hits[0]-round(.05*rate)) > .02*rate:
        raise ValueError("Double-steal onset outside 20 ms tolerance")
    shift = int(hits[0]-round(.05*rate))
    z = resample_poly(x[start+shift:],48000,rate)
    return z,shift


def build(path,plugin,mode,origin,output):
    sr,data = wavfile.read(path)
    result,_ = identify(mode,sr,data)
    if not result["confirmed_on_holdout"]:
        raise ValueError("Unresolved voice assignment. Inspect the window report first.")
    x = data.astype(float)
    if data.dtype.kind == 'i':
        x /= np.iinfo(data.dtype).max+1
    y,settings = render(plugin,mode,result["inferred"],sr,rotation=result["initial_rotation"])
    check,_ = identify(mode,sr,y)
    if not check["confirmed_on_holdout"] or check["inferred"] != result["inferred"]:
        raise ValueError("Plugin failed to reproduce the assignment")
    at = HOLDOUT[mode]
    frames = round((max(b for _,_,b in NOTES[mode])-at+.55)*48000)
    takes,shifts = [],[]
    for audio in (x,y):
        z,shift = excerpt(audio,sr,at)
        if len(z) < frames:
            raise ValueError("Incomplete release tail")
        z = z[:frames].copy()
        z[:240] *= np.linspace(0,1,240)
        z[-480:] *= np.linspace(1,0,480)
        takes.append(np.repeat(z[:,None],2,axis=1))
        shifts.append(shift)
    normalized = [z/np.max(abs(z)) for z in takes]
    if np.max(abs(normalized[0]-normalized[1])) < 1.e-5:
        raise ValueError("Identical comparison")
    pair,metrics = compare(takes)
    page,key = player([pair])
    result.update(origin=origin, sample_rate=sr, settings=settings, onset_offsets_samples=shifts,
                  input_sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                  midi_sha256=hashlib.sha256(Path(f"build/Reference/Probe-{mode}.mid").read_bytes()).hexdigest(),
                  plugin_sha256=hashlib.sha256((plugin/"Contents/MacOS/Bentriarch").read_bytes()).hexdigest(),
                  levels_lufs_dbtp=metrics, audioID=key)
    output.mkdir(parents=True,exist_ok=False)
    (output/"listen.html").write_text(page)
    (output/"session.json").write_text(json.dumps(result,indent=2)+"\n")
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode",choices=tuple(NOTES))
    parser.add_argument("wav",type=Path)
    parser.add_argument("plugin",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--origin",choices=("software","hardware"),required=True)
    args = parser.parse_args()
    report = build(args.wav,args.plugin,args.mode,args.origin,args.output)
    print(report["origin"],report["inferred"],report["levels_lufs_dbtp"],report["audioID"])
