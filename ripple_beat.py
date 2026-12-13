"""Ripple. Clock the chord envelopes directly inside the plug-in."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export, phrase
from rack_compare import compare, measure, np, rate, root, wavfile

plugin=str(Path(sys.argv[1]).resolve())
dest=root/"ripple"
dest.mkdir(exist_ok=True)
score=dest/"Ripple.mid"
notes=phrase(score,[(n,start,start+15.75) for start,keys in
                    [(0,(54,61,66,69)),(16,(54,61,67,69))] for n in keys])
parts=[]
with ZipFile(root/"Bentriarch-Ripple.zip","w",ZIP_DEFLATED) as z:
    z.write(score,score.name)
    for mode in ("Sustain","Ripple"):
        p=load_plugin(plugin)
        p.load_preset(str((root/"atlanta"/"Dusk.vstpreset").resolve()))
        p.attack,p.release,p.delay,p.feedback=3.,92.,.14,.22
        p.parameters["tapped_tempo"].raw_value=128/300
        p.clock_output_pulses,p.always_send_clock="4 PPQN",True
        p.attenuator_1_input_link,p.attenuator_1_amount="Clock Out",1.
        p.route_1_input_link="Atten 1"
        p.route_1_control="Key gate"
        p.route_1_amount=0.
        if mode=="Ripple":
            p.amp_trigger_route="Route 1"
        preset=dest/(mode+".vstpreset")
        preset.write_bytes(p.preset_data)
        z.write(preset,preset.name)
        q=load_plugin(plugin)
        q.load_preset(str(preset.resolve()))
        assert q.route_1_input_link=="Atten 1" and q.attenuator_1_input_link=="Clock Out"
        assert abs(q.parameters["tapped_tempo"].raw_value*300-128)<.01
        x=p(notes,duration=3.75,sample_rate=rate,buffer_size=127).T
        assert np.array_equal(x,q(notes,duration=3.75,sample_rate=rate,buffer_size=512).T)
        assert .001<np.std(x) and abs(x).max()<1
        parts.append(x.astype(float))
    bed=np.zeros_like(parts[0])
    for name in ("Sub","Bell","Air","Kick","Clap","Hats"):
        sr,pcm=wavfile.read(root/"atlanta"/f"{name}.wav")
        assert sr==rate and pcm.dtype==np.int32
        bed+=pcm[180000:360000].astype(float)/2147483647
    for x in [*parts,bed]:
        x[:96]*=np.linspace(0,1,96)[:,None]
        x[-960:]*=np.linspace(1,0,960)[:,None]
    balanced,metrics=compare(parts)
    gain=.37/max(abs(x).max() for x in balanced)
    for tag,mix in (("Keys",(balanced,metrics)),("Beat",compare([bed+gain*x for x in balanced]))):
        title="Ripple-"+tag
        export(dest,title,("Sustain "+tag,"Ripple "+tag),*mix)
        audio=root/(title+".wav")
        page=root/(title+"-ABX.html")
        sr,x=wavfile.read(audio)
        assert sr==rate and x.shape==(360000,2)
        clips=np.split(x.astype(float)/32767.,2)
        assert player([clips])[0]==page.read_text()
        values=[measure(c) for c in clips]
        assert abs(values[0][0]-values[1][0])<.1 and max(v[1] for v in values)<-1
        print(tag,"PCM loudness, true peaks, 127/512 preset recall and blind player PASS",values)
        for asset in (audio,page):
            z.write(asset,asset.name)
    z.writestr("Play.txt","""Ripple | Bentriarch 0.63 | 128 BPM
In a new instance load either preset and play Ripple.mid from beat one.
Both use the same two sustained chords and the same synth settings.
Sustain uses the keyboard gate. Ripple triggers the amp from Route 1.
Clock Out generates four pulses per quarter. Atten 1 passes those pulses
to Route 1, where the keyboard gate controls the gain. Release all notes
to stop new pulses reaching the amp. Always send clock is enabled in
these presets. Turn it off before connecting a clock output you want idle.
The comparison repeats at 3.75 seconds, first Sustain, then Ripple.
Keys isolates the synth. Beat adds identical Atlanta stems. Both ABX
pages compare software renders. No hardware recording was used.
""")
