"""Compare immediate and synchronized key starts with the same early MIDI."""
from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
import sys
from pedalboard import load_plugin
from phrase_compare import phrase,export
from rack_compare import compare,rate,root,np,wavfile

plugin=Path(sys.argv[1]).resolve()
dest=root/"key-grid"
dest.mkdir(exist_ok=True)
preset=root/"plain"/"Dusk.vstpreset"
path=dest/"Early.mid"
midi=phrase(path,[(key,start-.5,start+6.25)
    for start,notes in [(2,(54,61,66,69)),(10,(54,61,66,69)),
                        (18,(54,61,67,69)),(26,(54,61,67,69))]
    for key in notes])

parts=[]
for lock in (False,True):
    p=load_plugin(str(plugin))
    p.load_preset(str(preset.resolve()))
    assert p.arpeggiator and p.step_clock=="Internal"
    p.parameters["tapped_tempo"].raw_value=128./300
    assert p.tapped_tempo==128.
    p.division="1/16"
    p.swing=50.
    assert p.swing==50.
    p.lock_keys_to_grid=lock
    state=p.raw_state
    x=p(midi,duration=3.75,sample_rate=rate,buffer_size=127).T
    other=load_plugin(str(plugin))
    other.raw_state=state
    assert other.lock_keys_to_grid==lock
    y=other(midi,duration=3.75,sample_rate=rate,buffer_size=512).T
    assert np.array_equal(x,y) and np.isfinite(x).all()
    start=np.flatnonzero(np.max(abs(x),axis=1)>.0001)[0]
    expected=11250 if lock else 8437
    print("Grid" if lock else "Immediate","48 kHz onset",start,"expected trigger",expected)
    assert expected-1<=start<expected+500
    parts.append(x.astype(float))

bed=np.zeros_like(parts[0])
for stem in ("Sub","Bell","Air","Kick","Clap","Hats"):
    sr,pcm=wavfile.read(root/"atlanta"/f"{stem}.wav")
    assert sr==rate and pcm.dtype==np.int32
    bed+=pcm[180000:360000].astype(float)/2147483647
gain=.42/max(np.max(abs(x)) for x in parts)
for x in [bed,*parts]:
    x[:96]*=np.linspace(0,1,96)[:,None]
    x[-960:]*=np.linspace(1,0,960)[:,None]
for title,clips in (("Arp",parts),("Beat",[bed+gain*x for x in parts])):
    export(dest,"Grid-"+title,("Immediate "+title,"Locked "+title),*compare(clips))
with ZipFile(root/"Bentriarch-Grid.zip","w",ZIP_DEFLATED) as z:
    z.write(preset,"Steps.vstpreset")
    z.write(path,path.name)
    for tag in ("Arp","Beat"):
        for suffix in (".wav","-ABX.html"):
            item=root/("Grid-"+tag+suffix)
            z.write(item,item.name)
    z.writestr("Play.txt","""Bentriarch 0.37 | Grid | 128 BPM
Load Steps on a new instance. Presets replace saved pattern slots.
Play Early.mid from the beginning with Arp Division 1/16 and Swing 50%.
In I/O compare Lock keys to grid off and on. The MIDI chords arrive a
thirty-second note before the intended step. Each comparison plays the
immediate version first and switches to locked at 3.75 seconds.
Start from fresh playback. The grid is relative to plugin processing,
so a live DAW with pre-roll may have a different phase.
The beat adds drums, sub, bells and air. No hardware audio was used.
""")
