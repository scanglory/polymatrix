"""Flare, two bars of held chords with keyboard or sequenced envelopes."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export, phrase
from rack_compare import compare, measure, np, rate, root, wavfile

plugin = str(Path(sys.argv[1]).resolve())
dest = root/"independent"
score = dest/"Flare.mid"
midi = phrase(score,[(note,start,start+15.75) for start,chord in
                    [(0,(54,61,66,69)),(16,(54,61,67,69))] for note in chord])
parts = []
with ZipFile(root/"Bentriarch-Flare.zip","w",ZIP_DEFLATED) as z:
    z.write(score,score.name)
    for mode in ("Held","Gates"):
        preset = dest/f"Flare-{mode}.vstpreset"
        z.write(preset,preset.name)
        p = load_plugin(plugin)
        p.load_preset(str(preset.resolve()))
        assert p.sequence_keyboard=="Independent" and p.pattern_cv_only
        assert (p.amp_trigger_route,p.filter_trigger_route) == (
            ("Direct","Direct") if mode=="Held" else ("Route 1","Route 2"))
        state = p.raw_state
        x = p(midi,duration=3.75,sample_rate=rate,buffer_size=127).T
        q = load_plugin(plugin)
        q.raw_state = state
        assert np.array_equal(x,q(midi,duration=3.75,sample_rate=rate,buffer_size=512).T)
        assert np.isfinite(x).all() and .001<np.std(x) and abs(x).max()<1
        parts.append(x.astype(float))
    for x in parts:
        x[:96] *= np.linspace(0,1,96)[:,None]
        x[-960:] *= np.linspace(1,0,960)[:,None]
    bed = np.zeros_like(parts[0])
    for name in ("Sub","Bell","Air","Kick","Clap","Hats"):
        sr,pcm = wavfile.read(root/"atlanta"/f"{name}.wav")
        assert sr==rate and pcm.dtype==np.int32 and pcm.shape==(1440000,2)
        bed += pcm[180000:360000].astype(float)/2147483647
    bed[:96] *= np.linspace(0,1,96)[:,None]
    bed[-960:] *= np.linspace(1,0,960)[:,None]
    balanced,metrics = compare(parts)
    gain = .36/max(abs(x).max() for x in balanced)
    for tag,mix in (("Chords",(balanced,metrics)),("Beat",compare([bed+gain*x for x in balanced]))):
        title = "Flare-"+tag
        export(dest,title,("Held "+tag,"Gates "+tag),*mix)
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
    z.writestr("Play.txt","""Flare | Bentriarch 0.58 | 128 BPM
Load either preset in a fresh instance. Each replaces the sequence bank.
Start Flare.mid when the pattern starts. The two bars repeat at 3.75 seconds
in the comparisons. The first pass uses keyboard envelopes. The second uses
Route 1 for the amp and Route 2 for filter accents above MIDI velocity 93.
Both patterns run independently in CV only. The two MIDI chords supply pitch.
Try moving the Route 2 amount up toward zero to let softer steps open the filter.
The beat adds identical percussion, sub, air and bell stems to the chords.
""")
