"""Render one early program change through two independent 808 patterns."""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
import sys
import mido
from pedalboard import load_plugin
from anchor_beat import mix_bass
from blind_test import player
from phrase_compare import export
from rack_compare import compare, measure, np, rate, root, wavfile

bundle = Path(sys.argv[1]).resolve()
dest = root/"independent"
archive = root/"Bentriarch-Switch.zip"


def render(folder, queue, block, receive=True, at=None):
    p = load_plugin(str(bundle))
    p.load_preset(str((folder/"Switch.vstpreset").resolve()))
    assert p.pattern=="Sequence 1" and p.queue_sequence_changes
    assert p.receive_program_changes and not p.send_program_changes
    assert p.tapped_tempo==128 and p.sequence_keyboard=="Independent"
    p.queue_sequence_changes = queue
    p.receive_program_changes = receive
    events, t = [], 0.
    for msg in mido.MidiFile(folder/"Switch.mid"):
        t += msg.time
        if not msg.is_meta:
            assert msg.type=="program_change" and msg.program==1
            events.append((bytes(msg.bytes()),t if at is None else at))
    assert events[0][1]==(at if at is not None else 1.40625) and len(events)==1
    x = p(events,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
    assert p.pattern==("Sequence 2" if receive else "Sequence 1")
    assert .001<np.max(abs(x))<1 and np.isfinite(x).all()
    x[-960:] *= np.linspace(1,0,960)[:,None]
    return x


def build():
    mid=mido.MidiFile(ticks_per_beat=480)
    track=mid.add_track()
    track.append(mido.MetaMessage("set_tempo",tempo=mido.bpm2tempo(128)))
    track.append(mido.Message("program_change",program=1,time=1440))
    track.append(mido.MetaMessage("end_of_track",time=2400))
    mid.save(dest/"Switch.mid")
    control=render(dest,False,512,False)
    parts=[]
    for queue, expected in ((False,67500),(True,90000)):
        x=render(dest,queue,127)
        assert np.array_equal(x,render(dest,queue,512))
        start=np.flatnonzero(np.max(abs(x-control),axis=1)>.00001)[0]
        # The downbeat hits the same envelope in both patterns. Allow up
        # to 5 ms for the different pitches to diverge above the threshold.
        # The independent on-beat render below must match exactly.
        assert np.array_equal(x[:expected],control[:expected])
        assert expected<=start<expected+rate*.005
        print("Queued" if queue else "Immediate","first change at sample",start,
              "versus receive off, identical 127/512 PASS")
        parts.append(x)
    onbeat=render(dest,False,256,at=1.875)
    assert np.array_equal(parts[1],onbeat)
    print("Early queued change matches on-beat MIDI sample for sample PASS")
    export(dest,"Switch-Bass",("Immediate bass","Queued bass"),*compare(parts))
    export(dest,"Switch-Beat",("Immediate beat","Queued beat"),*mix_bass(parts))
    with ZipFile(archive,"w",ZIP_DEFLATED) as z:
        for name in ("Switch.vstpreset","Switch.mid"):
            z.write(dest/name,name)
        for name in ("Beat","Bass"):
            for ext in (".wav","-ABX.html"):
                path=root/("Switch-"+name+ext)
                z.write(path,path.name)
        z.writestr("Play.txt","""Switch | Bentriarch 0.40 | 128 BPM
Open Switch.vstpreset on a fresh instance. Loading it replaces the sequence bank.
The bass runs independently. Switch.mid contains one program change on beat 4,
with no keyboard notes. The file requests Sequence 2 (raw MIDI value 1).
For a host that strips program messages, automate Pattern from Sequence 1
to Sequence 2 on beat 4. Start at the beginning of the first sequence.
Both clips play two bars with Queue off then two with Queue on at 3.75 s.
With Queue on the first pattern finishes before the second takes over.
The beat adds the same backing to both versions. All sounds are software.
The HTML files are offline blind tests.
""")


def replay():
    with TemporaryDirectory() as tmp:
        folder=Path(tmp)
        with ZipFile(archive) as z:
            assert z.testzip() is None and len(z.namelist())==7
            assert all(Path(name).name==name for name in z.namelist())
            z.extractall(tmp)
        for name in ("Beat","Bass"):
            sr,x=wavfile.read(folder/f"Switch-{name}.wav")
            assert sr==rate and x.shape==(360000,2)
            pair=np.split(x.astype(float)/32767,2)
            assert player([pair])[0]==(folder/f"Switch-{name}-ABX.html").read_text()
            levels=[measure(x) for x in pair]
            assert abs(levels[0][0]-levels[1][0])<.1 and max(m[1] for m in levels)<-1
            print(name,"PCM16 blind file and loudness PASS",levels)
        for i,queue in enumerate((False,True)):
            x=render(folder,queue,256)
            gain=np.sum(x*pair[i])/np.sum(x*x)
            assert gain>0 and np.max(abs(x*gain-pair[i]))<.51/32767
        print("Archive MIDI and two-slot preset replay at 256 frames within PCM16 rounding PASS")


if __name__=="__main__":
    if "--replay" not in sys.argv:
        build()
    replay()
