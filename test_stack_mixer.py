"""Check wrong wiring, missing takes, model rejection and blind stack trials."""
from pathlib import Path
from tempfile import TemporaryDirectory
import sys
import numpy as np
from scipy.io import wavfile

import mixer_profile
import mixer_abx
from mixer_stacks import STACKS


def reject(action,message):
    try:
        action()
    except ValueError as exc:
        assert message in str(exc),exc
    else:
        raise AssertionError(message)


plugin = Path(sys.argv[1])
midi = Path("build/Reference/Mixer.mid").read_bytes()
for sr in (48000,96000):
    folder = Path("build/curve-taps")/str(sr)
    with TemporaryDirectory() as temp:
        root = Path(temp)
        for f in folder.glob("*.wav"):
            if f.stem not in STACKS:
                (root/f.name).symlink_to(f.resolve())
        base = mixer_profile.build(root,plugin,root/"baseline","software")
        assert len(base["rounded_relative_rms"])==19
        reject(lambda:mixer_profile.build(root,plugin,root/"bad","software",True),"Incomplete")
        for name in STACKS:
            if name != "Quartet-03":
                (root/(name+".wav")).symlink_to((folder/(name+".wav")).resolve())
        reject(lambda:mixer_profile.build(root,plugin,root/"bad","software"),"Incomplete")
        path = root/"Quartet-03.wav"
        _,x = wavfile.read(folder/path.name)
        def check(y,reason):
            wavfile.write(path,sr,y)
            reject(lambda:mixer_profile.build(root,plugin,root/"bad","software"),reason)
            assert not (root/"bad").exists()
        check(x[:,[0,1,3,2,4]],"triangle")
        check(x[:,:4],"aligned")
        check(x*np.array([1,1,1,1,.85]),"5% RMS error on Quartet-03")
        path.write_bytes((root/"Quartet-01.wav").read_bytes())
        reject(lambda:mixer_profile.build(root,plugin,root/"bad","software"),"Duplicate")
        path.write_bytes((folder/path.name).read_bytes())
        report = mixer_profile.build(root,plugin,root/"profile","software",True)
        assert report["controls"]==base["controls"]
        print(sr,"Hz frozen controls, original 24 takes, partial, swapped, missing, gain error and duplicate PASS",flush=True)
        for n in (3,4):
            audio,_ = mixer_abx.render(plugin,sr,n,.8,"Asymmetric",midi,1.12)
            reject(lambda:mixer_abx.prepare(sr,audio,7-n),"oscillator" if n==4 else "tuning")
            take = root/"line.wav"
            mixer_abx.write24(take,audio,sr)
            out = root/f"blind-{n}"
            result = mixer_abx.build(take,plugin,out,n,.8,"Asymmetric","software",
                                     profile=root/"profile/Mixer profile.json")
            for side in ("reference","plugin"):
                rows = np.array(result[side])
                assert rows.shape==(3,len(result["columns"]))
                assert np.max(abs(rows[:,[1,4,6,8][:n]]-[220,337,271,407][:n])) < .3
            levels = np.array(result["playback_lufs_dbtp"])
            delta = np.max(abs(levels[0,:,0]-levels[1,:,0]))
            assert delta <= .2 and np.max(levels[:,:,1]) <= -1
            page = (out/"listen.html").read_text()
            assert page.count(result["audioID"])==1
            if sr==48000:
                Path(f"build/Mixer-{n}-ABX.html").write_text(page)
            print(sr,n,"oscillators, three matched pairs, max LU difference",round(delta,3),
                  result["audioID"],"PASS",flush=True)
