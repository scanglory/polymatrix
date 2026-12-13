"""Package the VST3 Deep Tone sweep and a level-matched Atlanta beat."""
from zipfile import ZipFile, ZIP_DEFLATED
import mido
import sys
from anchor_beat import mix_bass
from blind_test import player
from phrase_compare import export
from rack_compare import compare, measure, np, rate, root, wavfile

if sys.argv[1:] not in ([],["--mixer"]):
    raise SystemExit("Usage: deep_tone_beat.py [--mixer]")
title_base = "Cinder" if sys.argv[1:] else "Fathom"
folder=root/"deep"
score=folder/f"{title_base}.mid"
midi=mido.MidiFile(ticks_per_beat=480)
track=midi.add_track()
track.append(mido.MetaMessage("set_tempo",tempo=mido.bpm2tempo(128)))
last=0
events=[]
for key,start,length in [(30,0,8.6),(30,10,2.5),(42,13,1.3),(30,14,1.6),
                         (30,16,4.6),(33,22,2.6),(31,26,2.25),(30,28,3.1)]:
    for event,at in (("note_on",start),("note_off",start+length)):
        events.append((round(at*120),event,key))
for tick,event,key in sorted(events):
    track.append(mido.Message(event,note=key,velocity=114 if event=="note_on" else 0,time=tick-last))
    last=tick
track.append(mido.MetaMessage("end_of_track",time=3840-last))
midi.save(score)
parts=[]
for key in ("A","Sweep"):
    x=np.fromfile(root/f"{title_base}-{key}.f32",dtype="<f4").reshape(-1,2).astype(float)
    assert x.shape==(180000,2) and np.isfinite(x).all() and .001<abs(x).max()<1
    x[:240]*=np.linspace(0,1,240)[:,None]
    x[-240:]*=np.linspace(1,0,240)[:,None]
    parts.append(x)
assert np.std(parts[0]-parts[1])>.001
with ZipFile(root/f"Bentriarch-{title_base}.zip","w",ZIP_DEFLATED) as z:
    for name in (f"{title_base} A.vstpreset",f"{title_base} B.vstpreset",score.name):
        z.write(folder/name,name)
    for tag,mix in (("808",compare),("Beat",mix_bass)):
        title=title_base+"-"+tag
        export(folder,title,("Static "+tag,"Sweep "+tag),*mix(parts))
        audio=root/(title+".wav")
        page=root/(title+"-ABX.html")
        sr,x=wavfile.read(audio)
        assert sr==rate and x.shape==(360000,2)
        clips=np.split(x.astype(float)/32767.,2)
        assert player([clips])[0]==page.read_text()
        values=[measure(c) for c in clips]
        assert abs(values[0][0]-values[1][0])<.1 and max(v[1] for v in values)<-1
        print(tag,"offline player, measured PCM loudness and true peaks PASS",values)
        for asset in (audio,page):
            z.write(asset,asset.name)
    feature = "Morph mixer" if title_base=="Cinder" else "Deep Tone"
    version = "0.59" if title_base=="Cinder" else "0.56"
    z.writestr("Play.txt",f"""{title_base} | Bentriarch {version} | 128 BPM
Use a fresh instance. Preset loading replaces the sequence bank.
Both presets include the two sounds. A starts at 0% and B at 100%.
Load {title_base} A, keep FX > {feature} enabled and play the two bars in {title_base}.mid.
For the second pass, automate Tone A to B from 0% to 100% over bar one.
Hold 100% through bar two. The recording uses 128-frame automation steps.
The MIDI contains notes only. The beat adds drums, bells and chords.
The comparisons repeat at 3.75 seconds and use matched loudness.
""")
