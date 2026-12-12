"""Two fixed-gain comparisons. Measure integrated loudness, never normalize per note."""
import json
from pathlib import Path
import subprocess
import numpy as np
from scipy.io import wavfile

rate = 48000
root = Path("build")


def measure(audio):
    result = subprocess.run(
        ["ffmpeg", "-hide_banner", "-nostats", "-f", "f32le", "-ar", str(rate),
         "-ac", "2", "-i", "-", "-af", "loudnorm=print_format=json",
         "-f", "null", "-"], input=audio.astype("<f4").tobytes(),
        stderr=subprocess.PIPE, check=True).stderr.decode()
    report = json.loads(result[result.rindex("{"):result.rindex("}")+1])
    return float(report["input_i"]), float(report["input_tp"])


def compare(pair):
    metrics = [measure(x) for x in pair]
    level = min(-20., *(i - peak - 2 for i, peak in metrics))
    for _ in range(3):
        pair = [x * 10**((level - i)/20) for x, (i, _) in zip(pair, metrics)]
        metrics = [measure(x) for x in pair]
        if abs(metrics[0][0]-metrics[1][0]) < .1:
            break
    assert abs(metrics[0][0]-metrics[1][0]) < .1
    assert max(p for _, p in metrics) < -1
    assert np.max(np.abs(pair[0]-pair[1])) > .001
    return pair, metrics


def main():
    sequence = []
    for name, bar in (("808", 2), ("Glass", 0)):
        pair = []
        for folder in ("atlanta", "rack"):
            data = np.fromfile(root/folder/(name+".f32"), dtype="<f4").reshape(-1, 2)
            chunk = data[90000*bar:90000*(bar+2)].copy()
            fade = np.linspace(0, 1, 240)[:, None]
            chunk[:240] *= fade
            chunk[-240:] *= fade[::-1]
            pair.append(chunk)
        pair, metrics = compare(pair)
        for tag, data, (lufs, peak) in zip(("Bypass", "Rack"), pair, metrics):
            print(f"{len(sequence)*3.75:5.2f}s {name} {tag} {lufs:.2f} LUFS {peak:.2f} dBTP")
            sequence.append(data)
            wavfile.write(root/"rack"/f"{name}-{tag}.wav", rate, data.astype("float32"))
    wavfile.write(root/"Rack-AB.wav", rate, np.rint(np.concatenate(sequence)*32767).astype("<i2"))


if __name__ == "__main__":
    main()
