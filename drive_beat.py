"""Kiln. Matched high-drive comparison using the signed VST3 and Atlanta stems."""
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile
import sys
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import phrase, export
from rack_compare import compare, measure, np, rate, root, wavfile

bundle=Path(sys.argv[1]).resolve()
bank=Path(sys.argv[2]) if len(sys.argv)>2 else bundle.parent/"Factory sounds"
folder=root/"kiln"
folder.mkdir(exist_ok=True)
score=folder/"Kiln.mid"
# Short stabs leave the high harmonics exposed between the hats.
events=phrase(score,[(k,start+i/16,end) for start,end,keys in [
    (0,2.25,(66,73,76,81)),(3,3.75,(78,)),(6,7.5,(73,76,81,85)),
    (10,11,(78,81,85,90)),(13,14.75,(73,76,81,85)),
    (16,18.5,(62,69,73,78)),(21,22,(81,85,88,90)),
    (24,25.75,(64,71,76,80)),(27,27.75,(83,)),(30,31,(73,76,80,85))]
    for i,k in enumerate(keys)])
files=[score]
takes=[]
states=[]
for hq in (False,True):
    p=load_plugin(str(bundle))
    p.load_preset(str(bank/"Glass.vstpreset"))
    p.voice_mode,p.voice_allocation="Four notes","Reset"
    p.wave,p.osc_4_waveform="Pulse","Global"
    p.mixer_curve="Asymmetric"
    p.parameters["drive"].raw_value=((7.-.1)/7.9)**.5
    p.cutoff,p.delay,p.release=13200.,.09,80.
    for i in range(1,5):
        setattr(p,f"osc_{i}_level",.94)
        setattr(p,f"osc_{i}_range","4 ft")
        if i>1:
            setattr(p,f"osc_{i}_tune",0.)
    p.hq_drive=hq
    path=folder/("Kiln HQ.vstpreset" if hq else "Kiln Standard.vstpreset")
    path.write_bytes(p.preset_data)
    files.append(path)
    q=load_plugin(str(bundle))
    q.load_preset(str(path.resolve()))
    assert bool(q.hq_drive)==hq and abs(.1+7.9*q.parameters["drive"].raw_value**2-7)<.00001
    states.append({name:param.raw_value for name,param in q.parameters.items()})
    def play(unit,block):
        return unit(events,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
    y=play(p,127)
    assert np.isfinite(y).all() and .001<abs(y).max()<1
    assert np.array_equal(y,play(q,512))
    y[-960:]*=np.linspace(1,0,960)[:,None]
    takes.append(y)
assert {k for k,v in states[0].items() if v!=states[1][k]}=={"hq_drive"}
print("HQ drive only, preset reload, 127/512 exact PASS")
bed=np.zeros_like(takes[0])
for name in ("Kick","Sub","Air","Clap","Hats"):
    sr,pcm=wavfile.read(root/"atlanta"/(name+".wav"))
    assert sr==rate and pcm.dtype==np.int32
    bed+=pcm[180000:360000].astype(float)/2147483647
bed[:96]*=np.linspace(0,1,96)[:,None]
bed[-960:]*=np.linspace(1,0,960)[:,None]
gain=.29/max(abs(y).max() for y in takes)
for name,pair in (("Keys",takes),("Beat",[bed+gain*y for y in takes])):
    title="Kiln-"+name
    export(folder,title,("Standard "+name,"HQ "+name),*compare(pair))
    audio=root/(title+".wav")
    page=root/(title+"-ABX.html")
    sr,pcm=wavfile.read(audio)
    assert sr==rate and pcm.shape==(360000,2)
    clips=np.split(pcm.astype(float)/32767,2)
    assert player([clips])[0]==page.read_text()
    levels=[measure(y) for y in clips]
    assert abs(levels[0][0]-levels[1][0])<.1 and max(v[1] for v in levels)<-1
    print(name,"matched blind player PASS",levels)
    files.extend([audio,page])
with ZipFile(root/"Bentriarch-Kiln.zip","w",ZIP_DEFLATED) as z:
    for path in files:
        z.write(path,path.name)
    z.writestr("Play.txt","""Kiln | Bentriarch 0.76 | 128 BPM
Start with the isolated keys at a comfortable level. The first half uses
standard drive. At 3.75 seconds the same two bars repeat with HQ drive.
Listen to the high notes between the drum hits. Both are software renders.
To play live, load Kiln Standard in a fresh instrument and play Kiln.mid.
Open Mix and toggle HQ drive, or load Kiln HQ. Both presets replace the
sequence bank. For blind listening, open either ABX page in a browser.
""")
