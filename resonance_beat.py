"""Play a trap lead with only self-oscillating filters."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export, phrase
from rack_compare import compare, measure, np, rate, root, wavfile

plugin = str(Path(sys.argv[1]).resolve())
dest = root/"halo"
dest.mkdir(exist_ok=True)
original = dest/"Solo.vstpreset"
halo = dest/"Halo.vstpreset"
score = dest/"Halo.mid"
midi = phrase(score, [(66,0,3),(73,4,5),(81,6,9),(78,10,12),(69,13,15),
                      (66,16,19),(73,20,21),(81,22,25),(76,26,27),(73,28,31)])

def render(p, block):
    y = p(midi,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
    assert np.isfinite(y).all() and .001<np.max(abs(y))<1
    y[-960:] *= np.linspace(1,0,960)[:,None]
    return y

p = load_plugin(plugin)
for i in range(1,5):
    setattr(p, f"osc_{i}_level", 0.)
p.vcf_1_input = p.vcf_2_input = "Silent"
p.filter_mode = "Parallel HP + LP"
p.resonance_link = "Independent"
p.resonance_boost = True
p.cutoff, p.key_tracking, p.spacing = 220., 1., 1.
p.resonance, p.resonance_2 = 0., 1.
original.write_bytes(p.preset_data)
dry = render(p,127)
p.resonance = 1.
halo.write_bytes(p.preset_data)
wet = render(p,127)
q = load_plugin(plugin)
q.load_preset(str(halo))
assert q.resonance_boost and q.vcf_1_input=="Silent"
assert np.array_equal(wet,render(q,512))
assert np.std(wet-dry)>.001
q.load_preset(str(original))
assert np.array_equal(dry,render(q,256))
print("Both filter presets and MIDI replay sample-identical PASS")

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
with ZipFile(root/"Bentriarch-Halo.zip","w",ZIP_DEFLATED) as z:
    for file in (original,halo,score):
        z.write(file,file.name)
    for tag,pair,metrics in (("Lead",bells,levels),("Beat",*compare(mixes))):
        name="Halo-"+tag
        export(dest,name,("Solo "+tag,"Halo "+tag),pair,metrics)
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
    z.writestr("Play.txt","""Halo | Bentriarch 0.47 | 128 BPM
Load Solo and play Halo.mid in a fresh instance. Repeat with Halo.
Both presets replace the sequence bank. Start at low monitor volume.
Both filter inputs are silent. Solo plays the low-pass filter alone.
At 3.75 seconds Halo adds a high-pass filter one octave above it.
Try changing Spacing on Flow. Both listening pages run offline.
These two software patches share the same backing track.
""")
