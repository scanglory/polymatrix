"""Parallel envelope and oscillator routing on an Atlanta bell line."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export, phrase
from rack_compare import compare, measure, np, rate, root, wavfile

plugin = str(Path(sys.argv[1]).resolve())
folder = Path(sys.argv[2]) if len(sys.argv)>2 else Path(plugin).parent/"Factory sounds"
dest = root/"prism"
dest.mkdir(exist_ok=True)
original = folder/"Glass.vstpreset"
prism = dest/"Prism.vstpreset"
score = dest/"Prism.mid"
midi = phrase(score, [(66,0,3),(73,4,5),(81,6,9),(78,10,12),(69,13,15),
                      (66,16,19),(73,20,21),(81,22,25),(76,26,27),(73,28,31)])

def render(p, block):
    y = p(midi,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
    assert np.isfinite(y).all() and .001<np.max(abs(y))<1
    y[-960:] *= np.linspace(1,0,960)[:,None]
    return y

p = load_plugin(plugin)
p.load_preset(str(original))
p.attenuator_1_input="Filter env"
p.attenuator_1_amount=.43
p.route_1_input,p.route_1_amount="Osc 1",.58
p.route_2_input,p.route_2_amount="Osc 3",.46
plain = dest/"Glass direct.vstpreset"
plain.write_bytes(p.preset_data)
dry = render(p,127)
sockets=[f"mult_{i}_socket_{j}" for i in (1,2) for j in range(1,5)]
values=["Atten 1","CV Cutoff 1","CV Cutoff 2","CV Delay mix",
        "Route 1","Route 2","Audio VCF 1","Audio VCF 2"]
for name,value in zip(sockets,values):
    setattr(p,name,value)
prism.write_bytes(p.preset_data)
wet = render(p,127)
q = load_plugin(plugin)
q.load_preset(str(prism))
assert all(getattr(q,n)==v for n,v in zip(sockets,values))
assert np.array_equal(wet,render(q,512))
assert np.std(wet-dry)>.001
for group in (0,4):
    q.load_preset(str(prism))
    for name in sockets[group:group+4]:
        setattr(q,name,"Off")
    assert np.std(wet-render(q,256))>.0001
for name in sockets:
    setattr(q,name,"Off")
assert np.array_equal(dry,render(q,256))
print("Preset recall, independent mult effects and disconnect null PASS")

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
with ZipFile(root/"Bentriarch-Prism.zip","w",ZIP_DEFLATED) as z:
    for file in (plain,prism,score):
        z.write(file,file.name)
    for tag,pair,metrics in (("Bells",bells,levels),("Beat",*compare(mixes))):
        name="Prism-"+tag
        export(dest,name,("Glass "+tag,"Prism "+tag),pair,metrics)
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
    z.writestr("Play.txt","""Prism | Bentriarch 0.50 | 128 BPM
Use a fresh instance. Load Glass direct and play Prism.mid, then load Prism.
Both presets replace the sequence bank. Only the eight mult sockets change.
At 3.75 seconds Mult 1 sends the filter envelope to both cutoffs and delay mix.
Mult 2 combines oscillators 1 and 3 and feeds both filter inputs.
In CV > Mults, remove Route 2 to hear the higher partial disappear.
Try changing Attenuator 1 amount to vary the echo on each attack.
Both stereo mixes share identical backing. The blind pages run offline.
""")
