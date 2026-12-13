"""Measure paired dry/wet A3 captures and build a matched wet-only blind test."""
import argparse
import json
from pathlib import Path
import numpy as np
from scipy.signal import resample_poly
from reference_abx import load, match, player, render, sha, stimulus, write24


def record(plugin, folder, rate, mode):
    folder.mkdir(parents=True,exist_ok=False)
    for name,mix in (("dry",0.),("wet",1.)):
        config=dict(delay=mix,delay_circuit="Bright",bucket_delay=mode,
                    delay_time=375.,delay_spacing=0.,delay_motion=0.,feedback=0.)
        y,settings=render(plugin,"Saw",rate,delay_settings=config)
        write24(folder/f"Delay-{name}.wav",y,rate)
    return settings


def analyze(folder):
    data=[]
    hashes=[]
    for name in ("dry","wet"):
        file=folder/f"Delay-{name}.wav"
        sr,x=load(file)
        if sr not in (48000,96000) or x.shape!=(sr*10,2) or np.max(abs(x))>=.999:
            raise ValueError("Expected ten seconds of unclipped stereo at 48 or 96 kHz")
        if data and sr!=rate:
            raise ValueError("Mismatched sample rates")
        rate=sr
        data.append(x)
        hashes.append(sha(file.read_bytes()))
    rows=[]
    clips=[]
    for at in (1,4,7):
        starts=[]
        colors=[]
        levels=[]
        for side,x in enumerate(data):
            center=round((at+.375*side)*rate)
            section=x[center-rate//10:center+rate*13//10]
            frame=section.reshape(-1,rate//1000,2)
            rms=np.sqrt(np.mean(frame*frame,axis=1))
            sustain=rms[300:800].mean(axis=0)
            if np.min(sustain)<.0001 or np.any(rms[:60].max(axis=0)>.08*sustain) or np.any(rms[-120:].mean(axis=0)>.08*sustain):
                raise ValueError("Missing channel, incorrect timing, dry leakage or feedback")
            start=np.argmax(rms>.18*sustain,axis=0)-100
            if np.max(abs(start))>25 or np.ptp(start)>4:
                raise ValueError("Unexpected stereo arrival")
            starts.append(start)
            levels.append(sustain)
            mid=x[center+rate//4:center+3*rate//4]
            spectrum=abs(np.fft.rfft(mid*np.hanning(len(mid))[:,None],axis=0))**2
            hz=np.fft.rfftfreq(len(mid),1/rate)
            if np.max(abs(hz[np.argmax(spectrum,axis=0)]-220))>4:
                raise ValueError("Expected A3 in both channels")
            ratio=spectrum[(hz>=2500)&(hz<=8000)].sum(axis=0)/spectrum[hz<800].sum(axis=0)
            colors.append(10*np.log10(np.maximum(ratio,1e-15)))
        rows.append(dict(delay_ms=(375+starts[1]-starts[0]).tolist(),
                         gain_db=(20*np.log10(levels[1]/levels[0])).tolist(),
                         color_change_db=(colors[1]-colors[0]).tolist()))
        # Align to the dry take, preserving the measured delay error and stereo offset.
        start=round((at+.325+np.mean(starts[0])/1000)*rate)
        clip=data[1][start:start+rate*3//2].copy()
        if rate==96000:
            clip=resample_poly(clip,1,2,axis=0)
        fade=np.linspace(0,1,240)[:,None]
        clip[:240]*=fade
        clip[-240:]*=fade[::-1]
        clips.append(clip)
    return dict(rate=rate,dry_sha256=hashes[0],wet_sha256=hashes[1],notes=rows),np.stack(clips)


def build(source,plugin,out,mode,origin):
    ref,a=analyze(source)
    out.mkdir(parents=True,exist_ok=False)
    settings=record(plugin,out/"plugin",ref["rate"],mode)
    sim,b=analyze(out/"plugin")
    pairs,metrics=match((a,b))
    page,key=player(pairs)
    report=dict(source_declaration=origin,reference=ref,plugin=sim,wet_settings=settings,
                binary_sha256=sha((plugin/"Contents/MacOS/Bentriarch").read_bytes()),
                midi_sha256=sha(stimulus()),audioID=key,**metrics)
    (out/"report.json").write_text(json.dumps(report,indent=2,allow_nan=False)+"\n")
    (out/"listen.html").write_text(page)
    return report

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for key in ("source","plugin","out"):
        parser.add_argument(key,type=Path)
    parser.add_argument("--mode",choices=["Off","BBD bright","BBD dark"],default="BBD bright")
    parser.add_argument("--origin",choices=["software","hardware","unverified"],default="unverified")
    args=parser.parse_args()
    print(build(**vars(args))["audioID"])
