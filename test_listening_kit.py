"""Check the actual offline ZIP against the session IDs and remeasure its PCM."""
import base64
import hashlib
import io
import json
from pathlib import Path
from zipfile import ZipFile

from rack_compare import measure, np, rate, wavfile

ids = {}
for line in Path("evidence/listening-kit.txt").read_text().splitlines():
    title, digest, *_ = line.split()
    ids[title+".html"] = digest
assert len(ids) == len(set(ids.values())) == 12
with ZipFile("build/Bentriarch-Listening.zip") as kit:
    assert kit.testzip() is None
    assert set(kit.namelist()) == set(ids) | {"score_abx.py","Read me.txt"}
    for page, expected in ids.items():
        html = kit.read(page).decode()
        line = next(x for x in html.splitlines() if x.startswith("const encoded="))
        pairs = json.loads(line.removeprefix("const encoded=").removesuffix(";"))
        assert len(pairs) == (3 if page == "10-Mixer.html" else 1)
        sha = hashlib.sha256()
        differences = []
        for pair in pairs:
            assert len(pair) == 2 and pair[0] != pair[1]
            audio = []
            for clip in pair:
                data = base64.b64decode(clip, validate=True)
                sha.update(data)
                sr, pcm = wavfile.read(io.BytesIO(data))
                assert sr == rate and pcm.dtype == np.int16 and pcm.shape[1] == 2
                audio.append(pcm.astype(float)/32768)
            assert audio[0].shape == audio[1].shape
            a,b = map(measure,audio)
            assert max(a[1],b[1]) < -1 and min(a[0],b[0]) > -60
            differences.append(abs(a[0]-b[0]))
        assert sha.hexdigest() == expected and expected in html
        assert max(differences) < .1, (page,differences)
        print(page,"verified pairs",len(pairs),"maximum loudness difference",
              round(max(differences),2),"LU")
