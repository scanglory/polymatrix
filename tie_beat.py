"""Compare the same sequence with and without five incoming ties."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED

from pedalboard import load_plugin
from anchor_beat import mix_bass
from blind_test import player
from phrase_compare import export
from rack_compare import compare, measure, np, rate, root, wavfile

plugin = str(Path(sys.argv[1]).resolve())
folder = root/"independent"
presets = [folder/f"Slip-{name}.vstpreset" for name in ("Pulse", "Glide")]


def render(preset, sr, glide=True):
    p = load_plugin(plugin)
    p.load_preset(str(preset.resolve()))
    assert p.legato_glide and abs(p.glide-105)<.01 and p.tapped_tempo == 128
    assert p.sequence_keyboard == "Independent" and p.arpeggiator
    if not glide:
        p.glide = 0
    state = p.raw_state
    a = p([], duration=3.75, sample_rate=sr, buffer_size=127).T
    q = load_plugin(plugin)
    q.raw_state = state
    b = q([], duration=3.75, sample_rate=sr, buffer_size=512).T
    assert np.array_equal(a,b) and np.isfinite(a).all() and .001 < abs(a).max() < 1
    return a.astype(float)


for sr in (44100,96000,48000):
    parts = [render(p,sr) for p in presets]
    a,b = parts
    start = round(sr*3*3.75/32)
    first = np.flatnonzero(np.any(a != b,axis=1))[0]
    print("First difference",first,"expected gate",sr*2.83*3.75/32)
    assert round(sr*2.83*3.75/32)-2 <= first < start
    plain = render(presets[1],sr,False)
    assert np.array_equal(plain[:start],b[:start])
    for step in (3,4,14,23,24):
        pos = round(sr*step*3.75/32)
        section = slice(pos,pos+round(.095*sr))
        assert np.std(b[section]-plain[section]) > .001, (sr,step)
    print(sr, "Hz, identical opening, five glide transitions, 127/512 recall PASS")

for x in parts:
    x[:240] *= np.linspace(0,1,240)[:,None]
    x[-240:] *= np.linspace(1,0,240)[:,None]
with ZipFile(root/"Bentriarch-Slip.zip","w",ZIP_DEFLATED) as z:
    for path in presets:
        z.write(path,path.name)
    for tag,mix in (("808",compare),("Beat",mix_bass)):
        title = "Slip-"+tag
        export(folder,title,("Pulse "+tag,"Glide "+tag),*mix(parts))
        audio = root/(title+".wav")
        page = root/(title+"-ABX.html")
        sr,x = wavfile.read(audio)
        assert sr==rate and x.shape==(360000,2)
        clips = np.split(x.astype(float)/32767.,2)
        assert player([clips])[0]==page.read_text()
        values = [measure(c) for c in clips]
        assert abs(values[0][0]-values[1][0])<.1 and max(v[1] for v in values)<-1
        print(tag,"PCM loudness, true peaks and blind player PASS",values)
        for asset in (audio,page):
            z.write(asset,asset.name)
    z.writestr("Play.txt","""Slip | Bentriarch 0.57 | 128 BPM
Use a fresh instance. Loading a preset replaces the sequence bank.
Both presets play their own 32-step bass line. Set the host to 128 BPM.
The first two bars use separate attacks. At 3.75 seconds the same pattern
returns with ties into steps 4, 5, 15, 24 and 25. Both use 105 ms Legato Glide.
The beat adds the same percussion, chords, bells and kick ducking to each.
Each ABX page compares the two plug-in performances.
""")
