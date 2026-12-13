"""Single-take voice assignment probe. Times are seconds at 120 BPM."""
# Each oscillator occupies a separate register. Close pitches keep every
# fundamental in the bottom part of its octave, away from odd harmonics.
BASE = 65
FEET = (16, 8, 4, 2)
# (letter, note-on, note-off). The last phrase tests two successive steals.
NOTES = {
    "Duo": [("A",1,5),("B",1.5,4.5),("C",2,3.5),("D",6,7),
            ("A",8,11),("B",8.5,11.5),("C",9,10),("D",9.5,10.5)],
    "Four": [("A",1,6.5),("B",1.5,4),("C",2,5.5),("D",2.5,5),("E",3,4.5),
             ("A",7.5,9),("B",8,10),
             ("A",11,16),("B",11.5,16.5),("C",12,15.5),("D",12.5,14),
             ("E",13,14.5),("F",13.5,15)],
}
HOLDOUT = {"Duo": 8, "Four": 11}
PROFILES = ("Reset", "Reset + recall", "Paired", "Paired + update",
            "Paired + recall", "Update + recall")


def midi_notes(mode):
    return [(BASE + ord(k)-65, round(a*960), round(b*960)) for k,a,b in NOTES[mode]]


def targets(mode):
    """Hand predictions independent of the running DSP. Column order is OSC 1–4."""
    from voice_capture import CASES, EXTRA
    if mode == "Duo":
        training = [[row for _,row in case[-1]] for case in
                    [CASES["Duo"], CASES["DuoRecall"],
                     *(EXTRA[f"DuoPairs{i}"] for i in range(1,5))]]
        starts = ["AA--","AABB","CCBB","CCDD"]
        tails = ["--DD ---- ---- ----", "BBDD BBAA BB-- ----",
                 "--DD ---- ---- ----", "DDDD ---- ---- ----",
                 "BBDD BBAA BB-- ----", "BBDD AABB BBBB ----"]
    else:
        training = []
        for suffix in ("","Recall"):
            first = [row for _,row in CASES["Four"+suffix][-1][:10]]
            training.append(first + ["A---","AB--","-B--","----"])
        training += [[row for _,row in CASES[f"Pairs{i}"][-1]] for i in range(1,5)]
        starts = ["A---","AB--","ABC-","ABCD","EBCD","EFCD"]
        tails = ["EFC- -FC- --C- ---- ---- ----", "EFCB AFCB A-CB A--B ---B ----",
                 "EFC- -FC- --C- ---- ---- ----", "CCFE CCFF CCCC ---- ---- ----",
                 "EFCB AFCB A-CB A--B ---B ----", "BCEF ABCF AACB AABB BBBB ----"]
    times = sorted(t for _,a,b in NOTES[mode] for t in (a,b))
    result = {}
    for i,name in enumerate(PROFILES):
        prefix = starts.copy()
        if i >= 2:
            prefix[:3] = ["AAAA","AABB","CCBB" if mode=="Duo" else "AACB"]
        words = training[i] + prefix + tails[i].split()
        assert len(words) == len(times) == len(set(times))
        result[name] = dict(zip(times,words))
    return result
