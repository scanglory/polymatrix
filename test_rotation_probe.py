"""Blind policy identification and held-out tests for four-note rotation."""
import hashlib
import sys
from pathlib import Path

import numpy as np
from scipy.io import wavfile

from identify_voices import identify
from voice_abx import build, render
from voice_probe import HOLDOUT, ROTATION

plugin,folder = map(Path,sys.argv[1:])
folder.mkdir(parents=True,exist_ok=False)
mode = "Rotation"
rng = np.random.default_rng(404)
print("Software rotation controls",hashlib.sha256((plugin/"Contents/MacOS/Bentriarch").read_bytes()).hexdigest())
waves = {}
for i,name in enumerate(ROTATION):
    for phase in (range(4) if name.startswith("Rotate") else (0,)):
        x,_ = render(plugin,mode,name,48000,block=127 if i%2 else 512,rotation=phase)
        waves[name,phase] = x
        wavfile.write(folder/f"take-{len(waves)}.wav",48000,x)
        r,rows = identify(mode,48000,x)
        assert r["inferred"] == name and r["confirmed_on_holdout"] and r["initial_rotation"] == phase, (
            name,phase,r["training_conflicts"][name],r["holdout_conflicts"])
        print(name,phase,len(rows),"windows PASS",flush=True)
for i in rng.permutation(len(waves)):
    name,phase = list(waves)[i]
    x = waves[name,phase]
    noisy = np.rint((.36*x+.003+rng.normal(0,.0001,len(x)))*32767).astype("<i2")
    r,_ = identify(mode,48000,noisy)
    assert (r["inferred"],r["initial_rotation"],r["confirmed_on_holdout"]) == (name,phase,True)
print(len(waves),"anonymous noisy PCM16 renders PASS",flush=True)
cut = HOLDOUT[mode]*48000-2400
swaps = 0
for name in ROTATION:
    for other in ROTATION:
        if name == other:
            continue
        z = np.concatenate((waves[name,0][:cut],waves[other,0][cut:]))
        r,_ = identify(mode,48000,z)
        assert r["inferred"]==name and r["holdout_conflicts"], (name,other)
        swaps += 1
print(swaps,"wrong endings rejected PASS",flush=True)
for sr,phase in ((44100,1),(48000,2),(96000,3)):
    name = "Rotate + recall"
    x,_ = render(plugin,mode,name,sr,block=512,variation=True,rotation=phase)
    path = folder/f"rotation-{sr}.wav"
    wavfile.write(path,sr,np.rint(x*32767).astype("<i2"))
    result = build(path,plugin,mode,"software",folder/str(sr))
    assert result["inferred"]==name and result["initial_rotation"]==phase
    levels = result["levels_lufs_dbtp"]
    assert abs(levels[0][0]-levels[1][0]) < .1 and max(v[1] for v in levels)<-1
    print(sr,"held-out ABX",levels,result["audioID"],flush=True)
