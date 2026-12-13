"""Envelope-shaped linear FM through an attenuator on an Atlanta bell line."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export, phrase
from rack_compare import compare, measure, np, rate, root, wavfile

plugin = str(Path(sys.argv[1]).resolve())
folder = Path(plugin).parent/"Factory sounds"
dest = root/"chime"
dest.mkdir(exist_ok=True)
original = folder/"Glass.vstpreset"
chime = dest/"Chime.vstpreset"
score = dest/"Chime.mid"
midi = phrase(score, [(66,0,3),(73,4,5),(81,6,9),(78,10,12),(69,13,15),
                      (66,16,19),(73,20,21),(81,22,25),(76,26,27),(73,28,31)])

def render(p, block):
    y = p(midi,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
    assert np.isfinite(y).all() and .001<np.max(abs(y))<1
    y[-960:] *= np.linspace(1,0,960)[:,None]
    return y

p = load_plugin(plugin)
p.load_preset(str(original))
dry = render(p,127)
p = load_plugin(plugin)
p.load_preset(str(original))
p.attenuator_1_input="Osc 2"
p.attenuator_1_control="Filter env"
p.attenuator_1_amount=0.
p.osc_1_fm_utility="Atten 1"
p.osc_1_linear_fm=800.
assert abs(p.osc_1_linear_fm-800)<.1
assert p.preset_data[:4]==b"VST3"
chime.write_bytes(p.preset_data)
wet = render(p,127)
q = load_plugin(plugin)
q.load_preset(str(chime))
assert q.osc_1_fm_utility=="Atten 1" and q.attenuator_1_control=="Filter env"
assert np.array_equal(wet,render(q,512))
assert np.std(wet-dry)>.001
print("Chime preset and MIDI 127/512 sample-identical replay PASS")
q.osc_1_fm_utility="Direct"
assert np.array_equal(dry,render(q,256))
print("Returning to Direct restores Glass sample for sample PASS")

bed = np.zeros_like(dry)
for name in ("Sub","Air","Chords","Kick","Clap","Hats"):
    sr,pcm=wavfile.read(root/"atlanta"/f"{name}.wav")
    assert sr==rate and pcm.dtype==np.int32
    bed+=pcm[180000:360000].astype(float)/2147483647
bells,levels=compare([dry,wet])
gain=.34/max(np.max(abs(x)) for x in bells)
mixes=[bed+gain*x for x in bells]
for x in mixes:
    x[:96]*=np.linspace(0,1,96)[:,None]
    x[-960:]*=np.linspace(1,0,960)[:,None]
with ZipFile(root/"Bentriarch-Chime.zip","w",ZIP_DEFLATED) as z:
    for file in (original,chime,score):
        z.write(file,file.name)
    for tag,pair,metrics in (("Bells",bells,levels),("Beat",*compare(mixes))):
        name="Chime-"+tag
        export(dest,name,("Glass "+tag,"Chime "+tag),pair,metrics)
        audio=root/(name+".wav")
        page=root/(name+"-ABX.html")
        sr,pcm=wavfile.read(audio)
        assert sr==rate and pcm.shape==(360000,2)
        parts=np.split(pcm.astype(float)/32767,2)
        assert player([parts])[0]==page.read_text()
        measured=[measure(x) for x in parts]
        assert abs(measured[0][0]-measured[1][0])<.1 and max(m[1] for m in measured)<-1
        print(tag,"blind player and matched PCM16 PASS",measured)
        for file in (audio,page):
            z.write(file,file.name)
    z.writestr("Play.txt","""Chime | Bentriarch 0.46 | 128 BPM
Use a fresh instance. Load Glass and play Chime.mid. Then load Chime
and play the same notes. Both presets replace the current sequence bank.
The comparison switches to Chime at 3.75 seconds. Listen to the bell attack.
On CV, Attenuator 1 multiplies Osc 2 by the filter envelope. On Audio,
Osc 1 FM uses Atten 1 at 800 Hz. Try changing the filter decay.
The two mixes use identical backing. Both comparison pages run offline.
""")
