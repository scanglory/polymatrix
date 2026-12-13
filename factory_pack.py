"""Collect only the demo presets that passed recall in this packaging run."""
import sys
from pathlib import Path
import shutil

folder = Path(sys.argv[1])
target = folder/"Factory sounds"
target.mkdir()
files = {
    "atlanta": ["After Hours 808","Glass","Dusk","Haze"],
    "rack": ["Weight 808","Glass in orbit","Dusk in motion","Haze wide"],
    "trap": ["Night Shift 808","Night Shift pluck","Night Shift pad"],
    "mix": ["Asymmetric 808",None,"Dusk detuned"],
    "anchor": ["Wide Body 808"],
    "alloy": [None,"Glass Alloy"],
    "echo": [None,"Glass dark echo"],
    "returns": [None,"Glass Return"],
    "cv": [None,None,"Dusk pulse"],
    "plain": [None,None,"Steps"],
    "steps": [None,None,"Steps in motion"],
}
passed=[]
for category,names in files.items():
    log=(folder.parent/("steps.log" if category=="plain" else category+".log")).read_text()
    for part,name in zip(("808","Glass","Dusk","Haze"),names):
        if name is None:
            continue
        line=f"{name} preset recall PASS"
        if line not in log.splitlines():
            raise ValueError(line)
        passed.append(next(x for x in log.splitlines() if x.startswith(name+" VST3 preset,"))+" PASS")
        for ext in ("vstpreset","mid"):
            src=Path("build")/category/(part+"."+ext)
            if src.read_bytes()[:4] != (b"VST3" if ext=="vstpreset" else b"MThd"):
                raise ValueError(src)
            shutil.copyfile(src,target/(name+"."+ext))
if len(set(passed))!=20 or len(list(target.iterdir()))!=40:
    raise ValueError("Incomplete factory bank")
Path("evidence/factory.txt").write_text("\n".join(passed)+"\n")
