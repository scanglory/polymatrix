"""Verify a complete listening set, then report exact and Holm-adjusted scores."""
import argparse
import hashlib
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile

from score_abx import score


def summarize(folder, records):
    key = json.loads((folder/"Private.json").read_text())
    sessions = key["sessions"]
    results = []
    seen = set()
    if len(sessions) not in (2,3) or len(records)!=len(sessions):
        raise ValueError("Supply exactly one result per page")
    with ZipFile(folder/"Listen.zip") as z, TemporaryDirectory() as tmp:
        page = Path(tmp)/"listen.html"
        for path in records:
            record = json.loads(path.read_text())
            audio_id = record["audioID"]
            if audio_id in seen or audio_id not in sessions:
                raise ValueError("Duplicate or unrelated session")
            seen.add(audio_id)
            meta = sessions[audio_id]
            data = z.read(meta["file"])
            if hashlib.sha256(data).hexdigest()!=meta["page_sha256"]:
                raise ValueError("Listening page changed")
            page.write_bytes(data)
            result = score(page,record)
            results.append(dict(comparison=meta["comparison"],**result))
    # Holm step-down over the full set, including the repeat control.
    prior = 0.
    for i,row in enumerate(sorted(results,key=lambda r:r["one_sided_p"])):
        prior = min(1.,max(prior,(len(results)-i)*row["one_sided_p"]))
        row["holm_p"] = prior
    return dict(origin=key["origin"],shape=key["shape"],
                correction_cents=key["correction_cents"],
                scores=sorted(results,key=lambda r:r["comparison"]))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder",type=Path)
    parser.add_argument("records",type=Path,nargs="+")
    print(json.dumps(summarize(**vars(parser.parse_args())),indent=2))
