"""Trigger two Bentriarch instances from a single two-channel trap performance."""
from pathlib import Path
import sys
import mido
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from rack_compare import root, rate, np, compare, wavfile
from phrase_compare import phrase, export

plugin=Path(sys.argv[1]).resolve()
dest=root/"mirror"
dest.mkdir(exist_ok=True)
midi=dest/"Split.mid"
source=root/"independent"/"Afterglow.vstpreset"
bass_preset=root/"atlanta"/"808.vstpreset"
chords=dest/"Keys.mid"
bass=dest/"Bass.mid"
phrase(chords,[(note,bar,bar+14.75) for bar,chord in
               [(0,(54,61,66,69)),(16,(54,61,67,69))] for note in chord])
phrase(bass,[(30,0,7.5),(30,10,11.8),(42,13,14.8),(30,16,20.75),
             (33,22,23.5),(31,25,27.8),(30,28,31.75)])
mid=mido.MidiFile(ticks_per_beat=480)
for channel,path in enumerate((chords,bass)):
    track=mid.add_track()
    for msg in mido.MidiFile(path).tracks[0]:
        if not msg.is_meta:
            track.append(msg.copy(channel=channel))
        elif channel==0 or msg.type=="end_of_track":
            track.append(msg)
mid.save(midi)

def events(path):
    time=0.
    for msg in mido.MidiFile(path):
        time+=msg.time
        if not msg.is_meta:
            yield bytes(msg.bytes()),time

def play(channel,mode):
    p=load_plugin(str(plugin))
    p.load_preset(str((source if channel==1 else bass_preset).resolve()))
    if channel==1:
        assert p.pattern_cv_only and p.sequence_keyboard=="Independent"
        p.route_1_input="Key gate"
        p.route_2_input="Key pitch"
        p.cv_mirroring=mode
    p.midi_input_channel=str(channel)
    state=p.raw_state
    x=p(list(events(midi)),duration=3.75,sample_rate=rate,buffer_size=127).T
    other=load_plugin(str(plugin))
    other.raw_state=state
    other.midi_input_channel="All"
    y=other(list(events(chords if channel==1 else bass)),duration=3.75,
            sample_rate=rate,buffer_size=512).T
    assert np.isfinite(x).all() and .001<np.std(x) and np.max(abs(x))<1.
    assert np.array_equal(x,y),(channel,mode,np.max(abs(x-y)))
    print(channel,mode,"split track equals isolated MIDI at 127/512 frames PASS")
    return x.astype(float)

pads=[play(1,mode) for mode in ("Separate","Follow active")]
sub=play(2,"Bass")
bed=np.zeros_like(sub)
for name in ("Kick","Clap","Hats","Air","Bell"):
    sr,x=wavfile.read(root/"atlanta"/f"{name}.wav")
    assert sr==rate and x.dtype==np.int32
    bed+=x[180000:360000].astype(float)/2147483647
duck=np.ones((180000,1))
for hit in (0,10,13,16,22,28):
    i=hit*5625
    duck[i:i+16000]*=1-.83*np.exp(-23*np.arange(16000)/rate)[:,None]
sub*=.43*duck/np.max(abs(sub))
gain=.31/max(np.max(abs(x)) for x in pads)
for x in pads:
    x*=gain
for x in (bed,sub,*pads):
    x[:96]*=np.linspace(0,1,96)[:,None]
    x[-960:]*=np.linspace(1,0,960)[:,None]
assert np.std(pads[0]-pads[1])>.003
for title,parts in (("Keys",pads),("Beat",[bed+sub+x for x in pads])):
    export(dest,"Mirror-"+title,("Separate "+title,"Follow "+title),*compare(parts))
with ZipFile(root/"Bentriarch-Mirror.zip","w",ZIP_DEFLATED) as z:
    for path in (source,bass_preset,chords,bass,midi):
        z.write(path,"After Hours 808.vstpreset" if path==bass_preset else path.name)
    for title in ("Keys","Beat"):
        for suffix in (".wav","-ABX.html"):
            path=root/("Mirror-"+title+suffix)
            z.write(path,path.name)
    z.writestr("Play.txt","""Bentriarch 0.36 / Split / 128 BPM
Load the two VST3 presets on fresh instances. Loading replaces each sequence bank.
Send Split.mid to both instruments with MIDI channels preserved.
On Afterglow choose CV > MIDI IN 1. In More routes change the first input to
Key gate and the second to Key pitch. Start with Separate. Compare Follow active.
The played notes stay the same. The internal sequence takes over the filter controls.
On After Hours 808 choose CV > MIDI IN 2.
If the host merges MIDI channels, use Keys.mid and Bass.mid on their respective
tracks and leave both MIDI IN selectors on All. Both individual files use channel 1.
Start each take from a fresh instance so the independent sequence begins at step 1.
The comparison changes at 3.75 s. The beat includes additional drums, air and bells.
These are two software performances. No Matriarch recording was used.
""")
