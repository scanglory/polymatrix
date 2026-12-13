"""Align the Bentriarch 4x mixer decimator with its oscillator taps."""
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from fit_mixer import MARKS
from mixer_stacks import STACKS


def prepare(folder, rate, *, stacks=False):
    # The plugin uses duty .155, so the second stage is the 95-tap
    # guard evaluated on the odd input. The waveform
    # bus averages four points centered 1.5/4 frames after frame start.
    lag = 15/4 + (47-1)/2 + 1.5/4
    plan = {f"{group}-{mark}": 2 if group in ("Pair","Cross") else 1
            for group in ("Fit","Check","Pair","Cross","Between")
            for mark in (("10","12","14","16") if group == "Between" else MARKS)}
    if stacks:
        plan.update({name:len(marks) for name,marks in STACKS.items()})
    for name,channels in plan.items():
        path = folder/f"{name}.f32"
        raw = np.fromfile(path,dtype="<f4").reshape(-1,3 if channels <= 2 else channels+1)
        if len(raw) != 2*rate:
            raise ValueError(f"Unexpected host capture length in {path}")
        ticks = np.arange(16,len(raw))
        refs = [np.interp(ticks-lag,np.arange(len(raw)),raw[:,i]) for i in range(channels)]
        samples = np.column_stack([*refs, raw[ticks,-1]])
        wavfile.write(path.with_suffix(".wav"),rate,samples.astype("<f4"))


if __name__ == "__main__":
    for sr in (48000,96000):
        prepare(Path("build/mixer-taps")/str(sr),sr)
