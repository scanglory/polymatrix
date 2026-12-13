"""Software controls for single-take policy inference and held-out comparison."""
import base64
import io
import hashlib
import json
from pathlib import Path
import sys

import numpy as np
from scipy.io import wavfile

from identify_voices import identify
from rack_compare import measure
from voice_abx import build, render
from voice_probe import HOLDOUT, PROFILES


def reject(mode,rate,audio):
    try:
        result,_ = identify(mode,rate,audio)
    except ValueError:
        return
    assert not result["confirmed_on_holdout"],result


plugin, folder = map(Path,sys.argv[1:])
folder.mkdir(parents=True,exist_ok=False)
rng = np.random.default_rng(31)
print("Software controls only",hashlib.sha256((plugin/"Contents/MacOS/Bentriarch").read_bytes()).hexdigest())
for mode in ("Duo","Four"):
    at = HOLDOUT[mode]
    waves = []
    for i,profile in enumerate(PROFILES):
        x,_ = render(plugin,mode,profile,48000,block=127 if i%2 else 512)
        waves.append(x)
        wavfile.write(folder/f"{mode}-{i}.wav",48000,x)
    # Shuffle to keep decoding independent of render order. No filename,
    # metadata, parameter values or expected policy enter identify().
    for i in rng.permutation(len(PROFILES)):
        x = waves[i]
        report,rows = identify(mode,48000,x)
        assert report["inferred"] == PROFILES[i] and report["confirmed_on_holdout"], report
        pcm = np.rint((x*.36+rng.normal(0,.0001,len(x))+.003)*32767).astype("<i2")
        low,_ = identify(mode,48000,pcm)
        assert low["inferred"] == PROFILES[i] and low["confirmed_on_holdout"],low
        print(mode,PROFILES[i],len(rows),"windows, float and noisy PCM16 PASS",flush=True)
    swaps = 0
    cut = at*48000-2400
    for i,x in enumerate(waves):
        for j,z in enumerate(waves):
            if i == j:
                continue
            wrong,_ = identify(mode,48000,np.concatenate((x[:cut],z[cut:])))
            assert wrong["inferred"] == PROFILES[i] and wrong["holdout_conflicts"]
            swaps += 1
    x = waves[0]
    reject(mode,48000,x[:-48000])
    reject(mode,48000,x*0)
    reject(mode,48000,np.stack((x,x),axis=1))
    reject(mode,48000,x*100)
    reject(mode,48000,x+rng.normal(0,.01,len(x)))
    reject(mode,48000,np.roll(x,24000))
    reject(mode,48000,x+waves[-1])
    z = x.copy()
    z[0] = np.nan
    reject(mode,48000,z)
    print(mode,swaps,"swapped endings and eight invalid or conflicting controls rejected PASS",flush=True)
    for i,(fault,signal) in enumerate([
        ("swapped",np.concatenate((x[:cut],waves[-1][cut:]))),
        ("identical",x),
        ("late",np.roll(x,round(.04*48000))),
    ]):
        bad = folder/f"{mode}-{fault}.wav"
        wavfile.write(bad,48000,signal)
        output = folder/f"{mode}-{fault}"
        try:
            build(bad,plugin,mode,"software",output)
        except ValueError as exc:
            assert str(exc).startswith(("Unresolved","Identical","Double-steal")[i]),exc
        else:
            raise AssertionError(fault)
        assert not output.exists()
    print(mode,"ABX rejected wrong ending, identical audio and 40 ms offset PASS",flush=True)
    for rate in (44100,48000,96000):
        # A separate, slightly mistuned performance, saved as signed PCM.
        varied,_ = render(plugin,mode,PROFILES[-1],rate,block=512,variation=True)
        path = folder/f"{mode}-{rate}-variation.wav"
        wavfile.write(path,rate,np.rint(varied*32767).astype("<i2"))
        session = folder/f"{mode}-{rate}"
        result = build(path,plugin,mode,"software",session)
        assert result["origin"]=="software" and result["inferred"]==PROFILES[-1]
        html = (session/"listen.html").read_text()
        assert result["audioID"] in html
        encoded = next(line for line in html.splitlines() if line.startswith("const encoded="))
        pair, = json.loads(encoded.removeprefix("const encoded=").removesuffix(";"))
        raw = [base64.b64decode(clip,validate=True) for clip in pair]
        assert hashlib.sha256(b"".join(raw)).hexdigest()==result["audioID"]
        exported = []
        for wav in raw:
            sr,pcm = wavfile.read(io.BytesIO(wav))
            assert sr==48000 and pcm.dtype==np.int16 and pcm.shape[1]==2
            exported.append(measure(pcm.astype(float)/32768))
        assert abs(exported[0][0]-exported[1][0])<.1 and max(a[1] for a in exported)<-1
        assert json.loads((session/"session.json").read_text())["input_sha256"] == hashlib.sha256(path.read_bytes()).hexdigest()
        print(mode,rate,"held-out ABX PCM16",exported,result["audioID"],flush=True)
