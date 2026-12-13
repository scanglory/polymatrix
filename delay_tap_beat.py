"""Play the 128 BPM Steps arpeggiator against different delay clocks or feedback paths."""
from pathlib import Path
import sys
from zipfile import ZIP_DEFLATED, ZipFile
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export, phrase
from rack_compare import compare, measure, np, rate, root, wavfile

pulse = "--pulse" in sys.argv
ping = "--ping" in sys.argv
if ping:
    if pulse:
        raise SystemExit("Choose one comparison per run")
    sys.argv.remove("--ping")
if pulse:
    sys.argv.remove("--pulse")
title = "Switchback" if ping else "Lilt" if pulse else "Relay"
plugin = Path(sys.argv[1]).resolve()
bank = Path(sys.argv[2]) if len(sys.argv)>2 else plugin.parent/"Factory sounds"
dest = root/title.lower()
dest.mkdir(exist_ok=True)
score = dest/(title+".mid")
notes = [(n,at,at+length) for at,length,chord in (
    (0,6,(54,61,69)),(10,3,(66,73,81)),(16,6,(50,57,66)),(26,2,(61,66,69)))
    for n in chord]
midi = phrase(score,notes)
patches = []
parts = []
dry = []
for local in (False,True):
    p = load_plugin(str(plugin))
    p.load_preset(str(bank/"Steps.vstpreset"))
    assert p.arpeggiator and p.tapped_tempo==128 and p.delay_source=="Arp / Tap"
    p.delay_tempo=96.
    p.delay_motion=0.
    p.delay=.49
    p.feedback=.34
    p.feedback_path="Ping pong"
    p.independent_delay_tap=local and not pulse
    if ping:
        p.independent_delay_tap=True
        p.delay_tempo=150.
        p.clock,p.left_division="1/8","Dotted 1/8"
        p.feedback=.58
        p.feedback_path="Ping pong" if local else "Stereo"
        file=dest/("Ping Pong.vstpreset" if local else "Stereo.vstpreset")
    elif pulse:
        p.route_1_input,p.route_1_amount = "Aux square",1.
        p.parameters["aux_rate"].raw_value = ((6.4-.07)/(520-.07))**.2
        assert abs(p.aux_rate-6.4)<.0001,p.aux_rate
        if local:
            p.step_clock_utility=p.delay_sync_utility="Route 1"
            p.clock,p.left_division="Dotted 1/4","1/4"
        file=dest/("Lilt Triplets.vstpreset" if local else "Lilt Straight.vstpreset")
    else:
        file=dest/("Relay 96.vstpreset" if local else "Linked 128.vstpreset")
    file.write_bytes(p.preset_data)
    patches.append(file)
    def play(synth,block):
        y=synth(midi,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
        assert np.isfinite(y).all() and .001<np.max(abs(y))<1
        y[-1200:]*=np.linspace(1,0,1200)[:,None]
        return y
    q=load_plugin(str(plugin))
    q.load_preset(str(file))
    assert q.tapped_tempo==128
    if ping:
        assert q.independent_delay_tap and q.delay_tempo==150
        assert q.feedback_path==p.feedback_path and q.clock=="1/8" and q.left_division=="Dotted 1/8"
    else:
        assert q.independent_delay_tap==(local and not pulse) and q.delay_tempo==96
    y=play(p,127)
    assert np.array_equal(y,play(q,512))
    parts.append(y)
    q.delay=0.
    dry.append(play(q,256))
    if ping:
        q.delay=p.delay
        q.feedback=0.
        if local:
            assert np.array_equal(single,play(q,256))
        else:
            single=play(q,256)
assert np.array_equal(*dry) != pulse
diff=abs(parts[1]-parts[0])
first=np.flatnonzero(diff.max(axis=1)>1.e-6)[0]/rate
if ping:
    print("Dry notes and zero-feedback repeats identical. First feedback difference in seconds",first,flush=True)
    assert first>.19 and np.std(diff)>.0001
elif pulse:
    assert np.std(dry[0]-dry[1])>.001 and np.std(diff)>.001
    print("6.4 Hz utility to arp and delay, different dry rhythms, 127/512 replay PASS")
else:
    print("Dry arpeggios and recalled presets identical, first echo difference",first,flush=True)
    assert .233<first<.24 and np.std(diff)>.001
bed=np.zeros_like(parts[0])
for name in ("Sub","Air","Kick","Clap","Hats"):
    sr,pcm=wavfile.read(root/"atlanta"/f"{name}.wav")
    assert sr==rate and pcm.dtype==np.int32
    bed+=pcm[180000:360000].astype(float)/2147483647
gain=.35/max(np.max(abs(x)) for x in parts)
mixes=[bed+gain*x for x in parts]
for x in mixes:
    x[:96]*=np.linspace(0,1,96)[:,None]
    x[-960:]*=np.linspace(1,0,960)[:,None]
with ZipFile(root/("Bentriarch-"+title+".zip"),"w",ZIP_DEFLATED) as z:
    for file in (*patches,score):
        z.write(file,file.name)
    for tag,tracks in (("Arp",parts),("Beat",mixes)):
        name=title+"-"+tag
        names=("Straight "+tag,"Triplets "+tag) if pulse else ("Linked "+tag,"Relay "+tag)
        if ping:
            names=("Stereo "+tag,"Ping Pong "+tag)
        export(dest,name,names,*compare(tracks))
        audio=root/(name+".wav")
        page=root/(name+"-ABX.html")
        sr,pcm=wavfile.read(audio)
        assert sr==rate and pcm.shape==(360000,2)
        clips=np.split(pcm.astype(float)/32767,2)
        assert player([clips])[0]==page.read_text()
        levels=[measure(x) for x in clips]
        assert abs(levels[0][0]-levels[1][0])<.1 and max(v[1] for v in levels)<-1
        print(tag,"blind player and loudness PASS",levels)
        for file in (audio,page):
            z.write(file,file.name)
    z.writestr("Play.txt","""Switchback | Bentriarch 0.66 | 128 BPM
Start in a fresh instance as these presets replace the sequence bank.
Load Stereo and play Switchback.mid. Repeat with Ping Pong. The arpeggio
stays at 128 BPM and delay tap stays at 150 BPM. Time is an eighth note
and Spacing sets the left echo to a dotted eighth. Listen in headphones
at 3.75 seconds when feedback starts crossing between channels.
Both blind comparisons use software renders.
""" if ping else """Lilt | Bentriarch 0.55 | 128 BPM
Use a fresh instance. Both presets replace the sequence bank.
Play Lilt.mid with Straight, then Triplets. The comparison switches at 3.75 s.
Triplets sends the 6.4 Hz auxiliary square through Route 1 to Step clock
and Delay sync. One pulse advances one step. The left echo waits one
pulse and the right waits one and a half pulses after clock acquisition.
Both are software renders. The offline blind tests use the same MIDI.
""" if pulse else """Relay | Bentriarch 0.51 | 128 BPM
Use a fresh instance. Both patches replace the sequence bank.
Load Linked 128 and play Relay.mid. Repeat with Relay 96.
At 3.75 seconds the stereo delay changes to 96 BPM while the arpeggio
stays at 128 BPM. Listen in the gaps between chords. Both patches use
an eighth on the left and a dotted eighth on the right. In Flow, tap
three steady beats to change delay tempo. Choose Arp / Tap to relink.
The two blind players run offline and compare software patches.
""")
