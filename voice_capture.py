"""Decode audible note assignments from synchronized oscillator solo passes."""
import argparse
import csv
from pathlib import Path

import numpy as np
from scipy.io import wavfile

# Each row maps the four solo renders to played notes at a stable point in the
# corresponding 120 BPM reference clip. A dash means a closed mixer gate.
CASES = {
    "Duo": ("Duo", "Duo", "Reset", 0, [48, 55, 63, 60],
            [(1, "AA--"), (1.5, "AABB"), (2, "CCBB"), (3.5, "--BB"),
             (4.5, "----"), (5, "----"), (6, "DD--"), (7, "----")]),
    "DuoRecall": ("Duo", "Duo", "Reset + recall", 0, [48, 55, 63, 60],
                  [(1, "AA--"), (1.5, "AABB"), (2, "CCBB"), (3.5, "AABB"),
                   (4.5, "AA--"), (5, "----"), (6, "DD--"), (7, "----")]),
    "Four": ("Four", "Four notes", "Reset", 0, [48, 55, 63, 70, 77, 60],
             [(1, "A---"), (1.5, "AB--"), (2, "ABC-"), (2.5, "ABCD"),
              (3, "EBCD"), (4, "E-CD"), (4.5, "--CD"), (5, "--C-"),
              (5.5, "----"), (6, "----"), (7, "F---"), (8, "----")]),
    "FourRecall": ("Four", "Four notes", "Reset + recall", 0, [48, 55, 63, 70, 77, 60],
                   [(1, "A---"), (1.5, "AB--"), (2, "ABC-"), (2.5, "ABCD"),
                    (3, "EBCD"), (4, "EACD"), (4.5, "-ACD"), (5, "-AC-"),
                    (5.5, "-A--"), (6, "----"), (7, "F---"), (8, "----")]),
}
for i, (third, fifth, sixth, seventh, last) in enumerate([
    ("E-CD", "--CD", "--C-", "----", "--BB"),
    ("CCED", "CCDD", "CCCC", "----", "BBBB"),
    ("EACD", "-ACD", "-AC-", "-A--", "--BB"),
    ("ACDE", "AADC", "AACC", "AAAA", "BBBB"),
]):
    CASES[f"Pairs{i+1}"] = (
        "Pairs", "Four notes", "Reset", i+1, [48, 55, 60, 64, 72],
        [(1, "AAAA"), (1.5, "AABB"), (2, "AACB"), (2.5, "ABCD"), (3, "EBCD"),
         (4, third), (4.5, fifth), (5, sixth), (5.5, seventh), (6.5, "----"),
         (7.5, "AAAA"), (8, "AABB"), (9, last), (10, "----")])


def render(bundle, folder):
    from pedalboard import load_plugin
    import mido
    folder.mkdir(exist_ok=True, parents=True)
    for case, (clip, mode, policy, pair, _, _) in CASES.items():
        midi = mido.MidiFile(f"build/Reference/{clip}.mid")
        events, time = [], 0
        for msg in midi:
            time += msg.time
            if not msg.is_meta:
                events.append((bytes(msg.bytes()), time))
        for osc in range(1,5):
            p = load_plugin(str(bundle.resolve()))
            p.voice_mode = mode
            p.voice_allocation = policy
            p.paraphonic_unison = p.parameters["paraphonic_unison"].valid_values[pair]
            p.wave, p.detune, p.amp_sustain, p.release = "Triangle", 0., 1., 20.
            p.cutoff, p.resonance = 16000., 0.
            for i in range(1,5):
                setattr(p, f"osc_{i}_level", .5 if i==osc else 0.)
            audio = p(events, duration=time, sample_rate=48000, buffer_size=512)
            wavfile.write(folder/f"{case}-{osc}.wav",48000,audio[0])
            del p
        print("Rendered",case,flush=True)


def decode(rate, data, at):
    # Keep clear of transitions, including the reported 125 ms mixer gate.
    x = data[round(rate*(at+.21)):round(rate*(at+.45))]
    if len(x)<.23*rate:
        raise ValueError("Short recording")
    x=x-x.mean()
    if np.std(x)<1e-4:
        return "-"
    n=2**int(np.ceil(np.log2(rate*1.5)))
    spectrum=np.abs(np.fft.rfft(x*np.hanning(len(x)),n))
    peak=np.argmax(spectrum)
    if peak==0 or spectrum[peak]<.35*spectrum.sum()*len(x)/n:
        return "?"
    note=69+12*np.log2(peak*rate/n/440)
    return str(round(note)) if abs(note-round(note))<.35 else "?"


def analyze(folder, out):
    mismatches=total=0
    with out.open("w",newline="") as file:
        writer=csv.writer(file,lineterminator="\n")
        writer.writerow(["case","event_s","oscillator","software_target_midi","detected_midi"])
        for case, (_,_,_,_,notes,rows) in CASES.items():
            for osc in range(1,5):
                rate,x=wavfile.read(folder/f"{case}-{osc}.wav")
                if x.dtype.kind=='i':
                    x=x.astype(float)/(np.iinfo(x.dtype).max+1)
                if x.ndim!=1 or rate not in (44100,48000,96000) or not np.isfinite(x).all() or np.max(abs(x))>=.999:
                    raise ValueError(f"Invalid mono capture {case}-{osc}")
                for at, target in rows:
                    key=target[osc-1]
                    expected="-" if key=="-" else str(notes[ord(key)-65])
                    actual=decode(rate,x,at)
                    writer.writerow([case,at,osc,expected,actual])
                    total+=1
                    mismatches+=actual!=expected
    print(total,"oscillator windows,",mismatches,"differences from software target")
    return mismatches


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--plugin",type=Path)
    parser.add_argument("--out",type=Path,required=True)
    args=parser.parse_args()
    if args.out.suffix!=".csv":
        parser.error("Choose a CSV results path")
    if args.plugin:
        if args.folder.exists() and any(args.folder.iterdir()):
            parser.error("Use an empty directory for plugin renders")
        render(args.plugin,args.folder)
    raise SystemExit(bool(analyze(args.folder,args.out)))
