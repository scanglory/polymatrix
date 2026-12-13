"""Level-match live MIDI clock captures from PluginCheck clock-beat."""
from zipfile import ZipFile, ZIP_DEFLATED
from anchor_beat import mix_bass
from blind_test import player
from phrase_compare import export
from rack_compare import compare, measure, np, rate, root, wavfile

dest = root / "independent"
parts = []
for mode in (1, 2):
    x = np.fromfile(root / f"Run-{mode}.f32", dtype="<f4").reshape(-1, 2).astype(float)
    assert x.shape == (180000, 2) and np.isfinite(x).all()
    assert .001 < np.max(abs(x)) < 1
    x[-960:] *= np.linspace(1, 0, 960)[:, None]
    parts.append(x)

def rms(x):
    return np.sqrt(np.mean(x*x))

# Ignore the release immediately after the Stop command.
gap = [rms(x[76300:89000]) for x in parts]
print("Beat four bass RMS", gap)
assert gap[1] < .25 * gap[0]
assert all(rms(x[91000:103000]) > .01 for x in parts)
export(dest, "Run-Bass", ("Clock bass", "Transport bass"), *compare(parts))
export(dest, "Run-Beat", ("Clock beat", "Transport beat"), *mix_bass(parts))
archive = root / "Bentriarch-Run.zip"
with ZipFile(archive, "w", ZIP_DEFLATED) as z:
    z.write(dest / "Underpass.vstpreset", "Underpass.vstpreset")
    for part in ("Bass", "Beat"):
        path = root / f"Run-{part}.wav"
        page = root / f"Run-{part}-ABX.html"
        sr, pcm = wavfile.read(path)
        assert sr == rate and pcm.shape == (360000, 2)
        pair = np.split(pcm.astype(float)/32767, 2)
        assert player([pair])[0] == page.read_text()
        levels = [measure(x) for x in pair]
        assert abs(levels[0][0] - levels[1][0]) < .1 and max(m[1] for m in levels) < -1
        print(part, "PCM16 blind audio and loudness PASS", levels)
        for f in (path, page):
            z.write(f, f.name)
    z.writestr("Play.txt", """Run | Bentriarch 0.43 | 128 BPM
Two live Mac MIDI clock passes with identical drum and melodic backing.
The bass plays for two bars in Clock mode, then repeats in Clock + Run
mode at 3.75 seconds. The second pass drops the bass on beat four
and starts the sequence again on the next downbeat.
To try this, load Underpass on a fresh instance. It replaces the sequence bank.
Choose I/O MIDI in, leave Arp Run enabled and send clock at 24 PPQN to
Bentriarch Clock ... In. Send Start at tick 0, Stop at 72 and Start at 96.
Keep clock running for all 192 ticks. Timing varies with system scheduling.
The offline blind pages compare software modes. No hardware audio is used.
""")
with ZipFile(archive) as z:
    assert z.testzip() is None and len(z.namelist()) == 6
