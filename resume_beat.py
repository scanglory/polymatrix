"""Compare the same 808 sequence with and without keyed resume at 128 BPM."""
from pathlib import Path
import sys
from pedalboard import load_plugin
from anchor_beat import mix_bass, np, rate, root
from phrase_compare import phrase, export
from rack_compare import compare

plugin = str(Path(sys.argv[1]).resolve())
dest = root/"resume"
dest.mkdir(exist_ok=True)
events = phrase(dest/"Triggers.mid",[(30,0,7.8),(30,10,15.75),(30,16,21.75),
                                    (30,22,27.75),(30,28,31.75)])
bass=[]
for resume in (False,True):
    p=load_plugin(plugin)
    p.load_preset(str((root/"independent"/"Underpass.vstpreset").resolve()))
    p.sequence_keyboard="First note"
    p.resume_sequence=resume
    state=p.raw_state
    x=p(events,duration=3.75,sample_rate=rate,buffer_size=127).T
    other=load_plugin(plugin)
    other.raw_state=state
    y=other(events,duration=3.75,sample_rate=rate,buffer_size=512).T
    assert np.array_equal(x,y) and np.isfinite(x).all()
    assert .001 < np.std(x) and np.max(abs(x)) < 1.
    x=x.astype(float)
    x[-960:]*=np.linspace(1,0,960)[:,None]
    bass.append(x)
assert np.array_equal(bass[0][:56250],bass[1][:56250])
# The resumed phrase lands on the pair of rests at steps 9 and 10.
rms=[float(np.std(x[58500:66000])) for x in bass]
print("128 BPM, matching first trigger and 127/512 recall PASS")
print("Second trigger RMS, restart and resume",*rms)
assert rms[0] > 4*rms[1]
export(dest,"Resume-Solo",("Restart solo","Resume solo"),*compare(bass))
export(dest,"Resume-Beat",("Restart mix","Resume mix"),*mix_bass(bass))

from zipfile import ZipFile, ZIP_DEFLATED
with ZipFile(root/"Bentriarch-Resume.zip","w",ZIP_DEFLATED) as z:
    z.write(root/"independent"/"Underpass.vstpreset","Underpass.vstpreset")
    z.write(dest/"Triggers.mid","Triggers.mid")
    for file in sorted(dest.glob("*.wav")):
        z.write(file,file.name)
    for title in ("Resume-Beat","Resume-Solo"):
        for suffix in (".wav","-ABX.html"):
            z.write(root/(title+suffix),title+suffix)
    z.writestr("Play.txt", """Bentriarch 0.35 | 128 BPM | Two bars
Load Underpass on a fresh instance. The preset replaces the sequence bank.
Open Arp and switch Keyboard from Independent to First note. Keep Hold off.
Play Triggers.mid from the beginning. Compare Resume off and on.
The second key press either restarts the bass or continues into two rests.
Both comparison WAVs change to Resume at 3.75 seconds. Listen blind in the
HTML files. This is a software test using the same wheel-free MIDI twice.
The mixed clip includes drums and melodic parts outside the synth.
""")
