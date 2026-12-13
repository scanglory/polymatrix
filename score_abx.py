"""Recompute a completed offline ABX score against its original playable clips."""
import argparse
import base64
import hashlib
import json
from math import comb
from pathlib import Path


def score(page, record):
    line = next(line for line in page.read_text().splitlines() if line.startswith("const encoded="))
    pairs = json.loads(line.removeprefix("const encoded=").removesuffix(";"))
    digest = hashlib.sha256()
    if len(pairs) not in (1, 3):
        raise ValueError("Unknown audio layout")
    for pair in pairs:
        if len(pair)!=2:
            raise ValueError("Invalid pair")
        for clip in pair:
            digest.update(base64.b64decode(clip,validate=True))
    if record["version"]!=1 or record["audioID"]!=digest.hexdigest():
        raise ValueError("Wrong session version or audio ID")
    trials = record["trials"]
    if len(trials)!=12:
        raise ValueError("Expected 12 complete trials")
    correct=0
    for i, trial in enumerate(trials):
        if trial["take"]!=1+i%len(pairs):
            raise ValueError("Unexpected take order")
        if any(type(trial[k]) is not int or trial[k] not in (0,1)
               for k in ("answer","aIndex","xIndex")):
            raise ValueError("Invalid choice or order")
        if len(trial["plays"])!=3 or not all(type(n) is int and n>=1 for n in trial["plays"]):
            raise ValueError("Incomplete listening")
        correct+=int((trial["aIndex"]^trial["answer"])==trial["xIndex"])
    p=sum(comb(12,k) for k in range(correct,13))/4096
    return dict(audioID=digest.hexdigest(),correct=correct,trials=12,one_sided_p=p)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("page",type=Path)
    parser.add_argument("record",type=Path)
    args=parser.parse_args()
    print(json.dumps(score(args.page,json.loads(args.record.read_text())),indent=2))
