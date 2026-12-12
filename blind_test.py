"""Build a self-contained, offline ABX listening session from aligned stereo WAVs."""
import argparse
import base64
import io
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
    return base64.b64encode(data.getvalue()).decode("ascii")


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
    page = Path(__file__).with_name("blind_test.html").read_text()
    for slot, x in zip(("FIRST_WAV", "SECOND_WAV"), pair):
        page = page.replace(slot, encode(x))
    args.output.write_text(page)
