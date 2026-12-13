"""Build a self-contained, offline ABX listening session from aligned stereo WAVs."""
import argparse
import base64
import io
import hashlib
import json
from pathlib import Path

import numpy as np
from scipy.io import wavfile
from rack_compare import compare, rate


def load(path):
    sr, x = wavfile.read(path)
    if sr != rate or x.ndim != 2 or x.shape[1] != 2 or len(x) < rate:
        raise ValueError("Use aligned stereo 48 kHz files at least one second long")
    if x.dtype.kind == "i":
        x = x.astype(float) / (np.iinfo(x.dtype).max + 1)
    elif x.dtype.kind != "f":
        raise ValueError("Expected signed PCM or float")
    if not np.isfinite(x).all() or np.max(abs(x)) >= 1 or np.max(abs(x)) < .0001:
        raise ValueError("Check for clipping, non-finite values or silence")
    return x


def encode(x):
    data = io.BytesIO()
    wavfile.write(data, rate, np.rint(x*32767).astype("<i2"))
    return data.getvalue()


def player(takes):
    """Hash the actual PCM16 WAVs, independent of file names and metadata."""
    if len(takes) not in (1, 3):
        raise ValueError("Use one pair or three successive pairs")
    digest = hashlib.sha256()
    clips = []
    for pair in takes:
        if len(pair)!=2 or pair[0].shape != pair[1].shape:
            raise ValueError("Use aligned equal-length pairs")
        row = []
        for x in pair:
            if x.ndim!=2 or x.shape[1]!=2 or not np.isfinite(x).all() or np.max(abs(x))>=1:
                raise ValueError("Invalid stereo samples")
            audio = encode(x)
            digest.update(audio)
            row.append(base64.b64encode(audio).decode("ascii"))
        if row[0] == row[1]:
            raise ValueError("Clips are identical after export")
        clips.append(row)
    page = Path(__file__).with_name("blind_test.html").read_text()
    return page.replace("CLIP_PAIRS", json.dumps(clips)).replace("PAIR_HASH",digest.hexdigest()),digest.hexdigest()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("a", type=Path)
    parser.add_argument("b", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    if args.output.suffix != ".html":
        parser.error("Choose an HTML output file")
    pair = [load(args.a), load(args.b)]
    if pair[0].shape != pair[1].shape:
        parser.error("Match lengths and align the first transient before export")
    pair, metrics = compare(pair)
    print("ABX integrated LUFS and true peak dBTP", metrics)
    page, key = player([pair])
    print("Audio SHA-256",key)
    args.output.write_text(page)
