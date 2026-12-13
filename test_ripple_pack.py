"""Verify the shipped comparison and the playable patches beside the extracted VST3."""
from pathlib import Path
import sys
import mido
from pedalboard import load_plugin
from blind_test import player
from rack_compare import np, rate, wavfile, measure

bundle=Path(sys.argv[1]).resolve()
title=sys.argv[2] if len(sys.argv)>2 else "Ripple"
assert title in ("Ripple","Staircase")
folder=bundle.parent/title
presets=("Sustain","Ripple") if title=="Ripple" else ("Straight","Swing")
events=[]
t=0.
for m in mido.MidiFile(folder/f"{title}.mid"):
    t+=m.time
    if not m.is_meta:
        events.append((bytes(m.bytes()),t))
assert len(events)==16
sr,data=wavfile.read(folder/f"{title}-Keys.wav")
assert sr==rate and data.shape==(360000,2)
for name,target in zip(presets,np.split(data.astype(float)/32767,2)):
    p=load_plugin(str(bundle))
    p.load_preset(str(folder/(name+".vstpreset")))
    if title=="Ripple":
        assert p.amp_trigger_route==("Direct" if name=="Sustain" else "Route 1")
        assert p.route_1_control=="Key gate" and p.always_send_clock
    else:
        assert p.main_shape=="Staircase" and p.swing==(50 if name=="Straight" else 66)
        assert p.tapped_tempo==128 and not p.arpeggiator
    y=p(events,duration=3.75,sample_rate=sr,buffer_size=256).T.astype(float)
    y[:96]*=np.linspace(0,1,96)[:,None]
    y[-960:]*=np.linspace(1,0,960)[:,None]
    gain=np.sum(y*target)/np.sum(y*y)
    assert gain>0 and abs(y*gain-target).max()<.51/32767
    print(name,"packaged MIDI and 256-frame replay match PCM16 after level adjustment PASS")
for mode in ("Keys","Beat"):
    sr,data=wavfile.read(folder/f"{title}-{mode}.wav")
    assert sr==rate and data.shape==(360000,2)
    clips=np.split(data.astype(float)/32767,2)
    assert (folder/f"{title}-{mode}-ABX.html").read_text()==player([clips])[0]
    a,b=map(measure,clips)
    assert abs(a[0]-b[0])<.1 and max(a[1],b[1])<-1
    print(mode,"archive player, integrated LUFS and dBTP",a,b,"PASS")
