"""Software controls. Compare curves on the same VST3 with matching pitches."""
from pathlib import Path
from tempfile import TemporaryDirectory
import sys
import numpy as np
from mixer_abx import build,render,write24,prepare

bundle = Path(sys.argv[1]).resolve()
midi = Path("build/Reference/Mixer.mid").read_bytes()
with TemporaryDirectory() as temp:
    folder = Path(temp)
    for rate in (48000,96000):
        for tones in (1,2):
            audio,_ = render(bundle,rate,tones,1.,"Asymmetric",midi)
            path = folder/"take.wav"
            write24(path,audio,rate)
            output = folder/f"{tones}-{rate}"
            report = build(path,bundle,output,tones,1.,"Symmetric","software")
            assert report["source_declaration"] == "software"
            assert (output/"listen.html").read_text().count(report["audioID"])==1
            for side in ("reference","plugin"):
                rows = np.array(report[side])
                assert np.max(abs(rows[:,1]-220)) < .1
                if tones==2:
                    assert np.max(abs(rows[:,4]-220*2**(7/12))) < .1
            levels = np.array(report["playback_lufs_dbtp"])
            delta = np.max(abs(levels[0,:,0]-levels[1,:,0]))
            assert delta <= .2 and np.max(levels[:,:,1]) <= -1
            for bad in (audio * 0., audio[:,0], audio[:rate*4]):
                try:
                    prepare(rate,bad,tones)
                except ValueError:
                    continue
                raise AssertionError("Bad reference accepted")
            print(rate,tones,"oscillators, three pairs, max LU difference", round(delta,3),
                  report["audioID"],"PASS",flush=True)

with TemporaryDirectory() as temp:
    folder = Path(temp)
    for rate in (48000,96000):
        for tones in (1,2):
            audio,_ = render(bundle,rate,tones,.6,"Asymmetric",midi)
            path = folder/"take.wav"
            write24(path,audio,rate)
            output = folder/f"{tones}-{rate}"
            report = build(path,bundle,output,tones,.6,"Asymmetric","software",1.12)
            assert report["requested_settings"]["mixer_taper"]==1.12
            assert not np.allclose(report["reference"],report["plugin"])
            levels = np.array(report["playback_lufs_dbtp"])
            assert np.max(abs(levels[0,:,0]-levels[1,:,0]))<=.2 and np.max(levels[:,:,1])<=-1
            print(rate,tones,"oscillators, 3.00 versus 1.12 matched blind trials PASS",flush=True)
