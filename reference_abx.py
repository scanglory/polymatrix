"""Build a local 12-trial blind test from three dry A3 notes and the actual VST3."""
import argparse
import hashlib
import io
import json
import math
from pathlib import Path
import wave

import mido
import numpy as np
from pedalboard import load_plugin
from scipy.signal import resample_poly

from blind_test import player
from capture import inspect
from a3_midi import stimulus
from compare import load
from rack_compare import measure, rate as playback_rate


def sha(data):
    return hashlib.sha256(data).hexdigest()


def render(bundle, shape, rate, block=127, *, delay_settings=None):
    settings = dict(wave=shape, voice_mode="Mono", osc_1_level=1., osc_2_level=0.,
                    osc_3_level=0., osc_4_level=0., wide_filter=True, cutoff=18000.,
                    key_tracking=0., spacing=0., resonance=0., amp_sustain=1.,
                    attack=2., release=2., drive=1., detune=0., delay=0., noise=0.)
    if delay_settings:
        settings.update(delay_settings)
    plug = load_plugin(str(bundle.resolve()))
    for name, value in settings.items():
        # Rewriting the factory drive through host text rounds it away from unity.
        if name != "drive":
            setattr(plug, name, value)
        actual = getattr(plug, name)
        if isinstance(value, bool):
            if bool(actual) != value:
                raise ValueError(name)
        elif isinstance(value, str):
            if actual != value:
                raise ValueError(name)
        elif not math.isclose(float(actual), value, rel_tol=.001, abs_tol=.001):
            raise ValueError(f"Unexpected parameter {name}: {actual}")
    events, t = [], 0.
    for msg in mido.MidiFile(file=io.BytesIO(stimulus())):
        t += msg.time
        if not msg.is_meta:
            events.append((bytes(msg.bytes()), t))
    if t != 10 or [time for _, time in events] != [1,2,4,5,7,8]:
        raise ValueError("Unexpected MIDI timing")
    stereo = plug(events, duration=t, sample_rate=rate, buffer_size=block).T.copy()
    return stereo, settings


def write24(path, data, rate):
    if not np.isfinite(data).all() or np.max(abs(data))>=.999:
        raise ValueError("Invalid plugin output")
    with wave.open(str(path),"wb") as f:
        f.setparams((2,3,rate,0,"NONE","NONE"))
        pcm = np.rint(data*8388607).astype("<i4")
        f.writeframes(pcm.view(np.uint8).reshape(-1,4)[:,:3].tobytes())


def prepare(path):
    info = inspect(path)
    rate, data = load(path)
    if np.min(np.std(data,axis=0)) < .0001:
        raise ValueError("Missing stereo channel")
    rows = info["takes"]
    if max(abs(row["fundamental_hz"]-220) for row in rows) > 4:
        raise ValueError("Expected A3 within 4 Hz")
    if np.ptp([row["offset_ms"] for row in rows]) > 10:
        raise ValueError("Timing drift exceeds 10 ms")
    if np.ptp([row["rms_dbfs"] for row in rows]) > 1:
        raise ValueError("Level varies by more than 1 dB")
    clips=[]
    for at, row in zip((1,4,7),rows):
        # Preserve pre-attack and common stereo timing. The edge fade is
        # outside the gate. No pitch correction, time stretching or denoising.
        onset = round((at+row["offset_ms"]/1000)*rate)
        start = onset-rate//20
        segment = data[start:start+rate*3//2].copy()
        if np.min(np.std(segment,axis=0)) < .0001:
            raise ValueError("Missing stereo channel on a note")
        if rate != playback_rate:
            d=math.gcd(rate,playback_rate)
            segment=resample_poly(segment,playback_rate//d,rate//d,axis=0)
        fade=np.linspace(0,1,240)[:,None]
        segment[:240]*=fade
        segment[-240:]*=fade[::-1]
        clips.append(segment)
    return info,np.stack(clips)


def match(sources):
    # One gain for all three notes on each side. Check the actual PCM16
    # the listener will hear, including each individual pair.
    levels=[measure(x.reshape(-1,2)) for x in sources]
    if not np.isfinite(levels).all():
        raise ValueError("Unmeasurable audio")
    target=min(-20.,*(lufs-peak-2 for lufs,peak in levels))
    gains=[target-lufs for lufs,_ in levels]
    audio=[np.rint(x*10**(gain/20)*32767)/32767 for x,gain in zip(sources,gains)]
    notes=[[measure(clip) for clip in side] for side in audio]
    if not np.isfinite(notes).all() or max(peak for side in notes for _,peak in side)>-1:
        raise ValueError("Invalid loudness or inadequate true peak headroom")
    for left,right in zip(*notes):
        if abs(left[0]-right[0]) > .2:
            raise ValueError("Individual note mismatch exceeds 0.2 LU. Check gain consistency")
    return list(zip(*audio)), dict(gain_db=gains, raw_lufs_dbtp=levels, playback_lufs_dbtp=notes)


def build(path, bundle, shape, output, origin):
    ref, a=prepare(path)
    samples, settings=render(bundle,shape,ref["rate"])
    output.mkdir(parents=True,exist_ok=False)
    candidate=output/"plugin.wav"
    write24(candidate,samples,ref["rate"])
    sim,b=prepare(candidate)
    pairs, gain=match((a,b))
    page, key=player(pairs)
    binary=bundle/"Contents/MacOS/Bentriarch"
    report=dict(audioID=key, source_declaration=origin, reference=ref, plugin=sim,
                requested_settings=settings, binary_sha256=sha(binary.read_bytes()),
                stimulus_sha256=sha(stimulus()), playback_rate=playback_rate,
                preroll_ms=50, edge_fade_ms=5, **gain)
    (output/"report.json").write_text(json.dumps(report,indent=2,allow_nan=False)+"\n")
    (output/"listen.html").write_text(page)
    return report


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("recording",type=Path)
    parser.add_argument("plugin",type=Path)
    parser.add_argument("shape",choices=["Saw","Square","Triangle","Pulse"])
    parser.add_argument("output",type=Path)
    parser.add_argument("--origin",choices=["software","hardware","unverified"],default="unverified")
    args=parser.parse_args()
    result=build(args.recording,args.plugin,args.shape,args.output,args.origin)
    print("Audio ID",result["audioID"],"source declaration",args.origin)
