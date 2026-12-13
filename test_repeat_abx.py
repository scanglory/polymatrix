"""Known cents offsets and synthetic votes only. No human or hardware results."""
import argparse
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile

import numpy as np
from reference_abx import pitch_detail, render, write24
from repeat_abx import build
from score_repeat import summarize


def reject(fn,reason):
    try:
        fn()
    except ValueError as error:
        assert reason in str(error),error
    else:
        raise AssertionError(reason)


def check(plugin, out=None):
    for rate in (44100,48000,96000):
        t=np.arange(rate*3//2)/rate
        for cents in (-24.25,-.03,0.,.03,7.37,24.25):
            pitch=220*2**(cents/1200)
            y=np.sin(2*np.pi*pitch*t+.91)+.24*np.cos(4*np.pi*pitch*t)
            info=pitch_detail(np.column_stack((y,-.7*y)),rate)
            assert abs(info["cents_from_a3"]-cents)<.002,info
        y=np.sin(2*np.pi*230*t)
        reject(lambda:pitch_detail(np.column_stack((y,y)),rate),"A3")
        print(rate,"Hz known phase offsets, inverted stereo and wrong pitch rejection PASS",flush=True)
    for rate,shape,offsets in ((48000,"Saw",(7.37,7.04,7.66)),(96000,"Triangle",(-5.25,-5.52,-5.12))):
        with TemporaryDirectory() as tmp:
            root=Path(tmp)
            paths=[]
            for n,cents in enumerate(offsets):
                x,_=render(plugin,shape,rate,fine_cents=cents)
                path=root/f"pass-{n}.wav"
                write24(path,x,rate)
                paths.append(path)
            directory=out if out and rate==48000 else root/"test"
            report=build(paths,plugin,shape,directory,"software")
            assert len(report["sessions"])==3
            # Distinguish accuracy of the phase estimator (above) from the
            # float one-pole settling error in the actual 0.55 instrument.
            step = np.float32(220/rate)
            alpha = 1-np.exp(-1/(.004*rate))
            bound = 1200*np.log2(1+np.spacing(step)/(2*alpha*step))
            assert max(abs(np.array(report["pass_medians_cents"])-offsets))<bound+.002
            assert abs(report["correction_cents"]-offsets[0])<.01
            assert abs(report["renders"]["tuned"]["calibration_error_cents"])<.006
            error={k:v["held_out_error_cents"] for k,v in report["renders"].items()}
            assert abs(error["stock"])>5 and abs(error["tuned"])<.4
            with ZipFile(directory/"Listen.zip") as z:
                assert z.testzip() is None
                assert sorted(z.namelist())==["01.html","02.html","03.html","Read me.txt"]
            files=[]
            for i,(key,item) in enumerate(report["sessions"].items()):
                levels=np.asarray(item["playback_lufs_dbtp"])
                assert max(abs(levels[0,:,0]-levels[1,:,0]))<=.2 and levels[:,:,1].max()<=-1
                trials=[dict(take=j%3+1,aIndex=j%2,xIndex=(j//2)%2,
                             answer=j%2^(j//2)%2^int(j>=(12,10,6)[i]),plays=[1,1,1])
                        for j in range(12)]
                files.append(root/f"answer-{i}.json")
                files[-1].write_text(json.dumps(dict(version=1,audioID=key,trials=trials)))
            scores=summarize(directory,files[::-1])["scores"]
            assert sorted(row["holm_p"] for row in scores)==[3/4096,158/4096,2510/4096]
            reject(lambda:summarize(directory,files[:-1]),"exactly one")
            reject(lambda:summarize(directory,files[:2]+files[:1]),"Duplicate")
            reject(lambda:build(paths[:2]+paths[:1],plugin,shape,root/"invalid","software"),"Reused")
            if rate==48000:
                unison,_ = render(plugin,shape,rate)
                write24(paths[0],unison,rate)
                neutral = build(paths,plugin,shape,root/"neutral","software")
                assert neutral["correction_cents"]==0 and len(neutral["sessions"])==2
                write24(paths[0],unison*.5,rate)
                reject(lambda:build(paths,plugin,shape,root/"gain","software"),"gain across")
                write24(paths[0],unison[:-1],rate)
                reject(lambda:build(paths,plugin,shape,root/"short","software"),"ten seconds")
                print("Neutral tuning omits redundant page, cross-pass gain changes and truncation rejected PASS")
            print(rate,shape,"VST3 software offsets",offsets,"measured",report["pass_medians_cents"],
                  "correction",report["correction_cents"],"held-out cents",error,flush=True)
            print("Three blind pages, synthetic score verification, incomplete and duplicate rejection PASS",flush=True)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("plugin",type=Path)
    parser.add_argument("--out",type=Path)
    check(**vars(parser.parse_args()))
