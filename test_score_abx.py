"""Check a recorded browser fixture and reject incomplete or unrelated sessions."""
from copy import deepcopy
import json
from pathlib import Path
from score_abx import score

page=Path("build/abx-smoke/listen.html")
record=json.loads(Path("evidence/abx-automated.json").read_text())
assert all(t["answer"]==0 for t in record["trials"])
result=score(page,record)
assert result["correct"]==7 and result["one_sided_p"]==1586/4096
print("Automated Chrome playback, 12 fixed A votes, exported score reproduced PASS")
for n in range(13):
    data=deepcopy(record)
    for i,t in enumerate(data["trials"]):
        t["answer"]=t["xIndex"]^t["aIndex"]^int(i>=n)
    scored=score(page,data)
    assert scored["correct"]==n
    if n==10:
        assert scored["one_sided_p"]==79/4096
print("All 13 possible scores and exact tail at 10 of 12 PASS")
for case in ("id","order","trials","incomplete","answer"):
    data=deepcopy(record)
    if case=="id":
        data["audioID"]="0"*64
    if case=="order":
        data["trials"][0]["take"]=2
    if case=="trials":
        data["trials"].pop()
    if case=="incomplete":
        data["trials"][0]["plays"]=[1,1,0]
    if case=="answer":
        data["trials"][0]["answer"]=2
    try:
        score(page,data)
    except ValueError:
        continue
    raise AssertionError(case)
print("Mismatched ID, unexpected order, missing trial, incomplete playback and invalid answer rejected PASS")
