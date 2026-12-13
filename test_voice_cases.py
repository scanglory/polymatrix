"""Deliberately swap real VST3 takes to check that oscillator policies are audible."""
from contextlib import redirect_stdout
import csv
from io import StringIO
from pathlib import Path
from tempfile import TemporaryDirectory
import sys
from voice_capture import EXTRA, analyze
from release_windows import analyze as releases

source = Path(sys.argv[1]).resolve()
for expected, wrong, first_event in (
    ("Reset", "Rotate", 4.),
    ("Reset", "FirstFree", 2.5),
    ("DuoPairs1", "DuoPairs2", 3.5),
    ("DuoPairs1", "DuoPairs3", 3.5),
    ("DuoPairs3", "DuoPairs4", 4.5),
):
    cases = {expected:EXTRA[expected]}
    with TemporaryDirectory() as temp:
        folder = Path(temp)
        for osc in range(1,5):
            (folder/f"{expected}-{osc}.wav").symlink_to(source/f"{wrong}-{osc}.wav")
        out = folder/"mismatch.csv"
        with redirect_stdout(StringIO()):
            count = analyze(folder, out, cases)
        with out.open() as f:
            events = [float(r["event_s"]) for r in csv.DictReader(f)
                      if r["software_target_midi"] != r["detected_midi"]]
        assert count == len(events) and min(events) == first_event
        closures = releases(folder,folder/"releases.csv",cases)
        assert any(row[-2] != "released" for row in closures)
        print(f"{wrong} substituted for {expected}: first difference {first_event:g} s, "
              f"{count} mismatched windows, release error detected PASS")
