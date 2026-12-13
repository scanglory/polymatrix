"""Two-bar level-matched 808 test of the taper or saturation curve."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
import mido
from pedalboard import load_plugin
from anchor_beat import mix_bass
from blind_test import player
from phrase_compare import export
from rack_compare import compare, measure, np, rate, root, wavfile

bundle = Path(sys.argv[1]).resolve()
curve = "--curve" in sys.argv
if curve:
    sys.argv.remove("--curve")
label = "Kiln" if curve else "Taper"
folder = Path(sys.argv[2]) if len(sys.argv) > 2 else bundle.parent / "Factory sounds"
dest = root / label.lower()
dest.mkdir(exist_ok=True)
preset = folder / "Asymmetric 808.vstpreset"
midi = preset.with_suffix(".mid")
events = []
t = 0.
for msg in mido.MidiFile(midi):
    t += msg.time
    if t >= 7.5:
        break
    if t >= 3.75 and not msg.is_meta:
        events.append((bytes(msg.bytes()), t - 3.75 + .5))
assert events and events[0][1]==.5

files=[]
def render(second):
    power = 1.12 if second or curve else 3.
    p=load_plugin(str(bundle))
    unity = p.parameters["drive"].raw_value
    p.load_preset(str(preset))
    if curve:
        p.parameters["drive"].raw_value = unity
        assert abs(p.drive-1) < .0001
    else:
        p.drive=1.
    p.osc_1_level=.64
    p.mixer_taper=power
    if curve and second:
        p.mixer_negative_limit,p.mixer_positive_limit,p.mixer_knee=.29,.61,.58
    setting = ("Pressed" if second else "Open") if curve else f"{power:.2f}"
    path=dest/f"{label} {setting}.vstpreset"
    path.write_bytes(p.preset_data)
    files.append(path)
    q=load_plugin(str(bundle))
    q.load_preset(str(path))
    assert q.mixer_curve=="Asymmetric" and abs(q.mixer_taper-p.mixer_taper)<.001
    a,b=[s(events,duration=4.25,sample_rate=rate,buffer_size=block) for s,block in ((p,127),(q,512))]
    assert np.array_equal(a,b) and np.isfinite(a).all() and .001<np.max(abs(a))<1.
    x=a[:,rate//2:].T.astype(float)
    x[:96]*=np.linspace(0,1,96)[:,None]
    x[-960:]*=np.linspace(1,0,960)[:,None]
    print(label,setting,"state and 127/512 replay PASS")
    return x

parts=[render(False),render(True)]
assert np.std(parts[1]-parts[0])>.001
with ZipFile(root/f"Bentriarch-{label}.zip","w",ZIP_DEFLATED) as z:
    for asset in (*files,midi):
        z.write(asset,asset.name)
    for tag,mix in (("Bass",compare),("Beat",mix_bass)):
        name=label+"-"+tag
        names=("Open "+tag,"Pressed "+tag) if curve else ("3.00 "+tag,"1.12 "+tag)
        export(dest,name,names,*mix(parts))
        audio=root/(name+".wav")
        page=root/(name+"-ABX.html")
        sr,pcm=wavfile.read(audio)
        assert sr==rate and pcm.shape==(360000,2)
        pair=np.split(pcm.astype(float)/32767,2)
        assert player([pair])[0]==page.read_text()
        levels=[measure(x) for x in pair]
        assert abs(levels[0][0]-levels[1][0])<.1 and max(m[1] for m in levels)<-1
        print(tag,"blind file and matched PCM16 PASS",levels)
        for asset in (audio,page):
            z.write(asset,asset.name)
    z.writestr("Play.txt","""Kiln | Bentriarch 0.54 | 128 BPM
Use a fresh instance at low monitor volume. Loading a preset replaces the sequence bank.
Play bars three and four of the MIDI after half a second of pre-roll.
The same phrase repeats at 3.75 seconds. Both use Taper 1.12 at unity Drive.
Open uses 0.40 / 0.90 limits with a 0.72 knee. Pressed uses 0.29 / 0.61 and 0.58.
Only the listening files are level matched. Both are software examples.
""" if curve else """Taper | Bentriarch 0.49 | 128 BPM
Use a fresh instance and low monitor volume. Both presets replace the sequence bank.
Play bars three and four of the MIDI with half a second of pre-roll.
At 3.75 seconds the same phrase repeats with Mix > Taper at 1.12 instead
of 3.00. Listen for upper harmonics in the bass. Both use the asymmetric
mixer at unity Drive with Osc 1 at 64%. The comparison files are loudness
matched. The presets retain the gain change. Both recordings are software.
""")
