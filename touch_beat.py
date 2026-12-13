"""Keep the score and sound fixed while varying only incoming velocity response."""
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
import mido
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export
from rack_compare import compare, measure, rate, root, np, wavfile

bundle = Path(sys.argv[1]).resolve()
dest = root/"touch"
curves = ("Linear", "Base", "Hard", "Soft")
score = [(0,78,108), (3,73,48), (5,69,72), (7,73,36), (10,76,94),
         (11.5,73,55), (13,66,80), (15,69,32), (16,78,117), (19,73,50),
         (21,69,78), (22,81,44), (23,76,93), (26,73,68), (28,67,54), (30,66,88)]


def velocity(name, v):
    # Independent integer form of the transfer laws (including rounding).
    n, d = {"Linear": (v, 1), "Base": (v*(127**2*2+(2*v-127)*(127-v)), 127**2*2),
            "Hard": (v*v, 127), "Soft": (v*(254-v), 127)}[name]
    return max(1, (2*n+d)//(2*d))


def write_score(path):
    mid = mido.MidiFile(ticks_per_beat=480)
    track = mid.add_track()
    track.append(mido.MetaMessage("set_tempo", tempo=mido.bpm2tempo(128)))
    last = 0
    for start, pitch, vel in score:
        tick = int(start*120)
        track.append(mido.Message("note_on", note=pitch, velocity=vel, time=tick-last))
        track.append(mido.Message("note_off", note=pitch, velocity=0, time=90))
        last = tick+90
    track.append(mido.MetaMessage("end_of_track", time=3840-last))
    mid.save(path)


def render(folder, curve, size, transform="Linear"):
    p = load_plugin(str(bundle))
    p.load_preset(str((folder/f"Glass {curve}.vstpreset").resolve()))
    assert p.velocity_curve == curve and not p.send_wheels
    assert abs(p.cutoff-500) < .01 and p.velocity_target == "Cutoff"
    assert abs(p.velocity_depth-.75) < .001
    events, t = [], 0.
    for msg in mido.MidiFile(folder/"Touch.mid"):
        t += msg.time
        if msg.type == "note_on":
            msg.velocity = velocity(transform, msg.velocity)
        if not msg.is_meta:
            events.append((bytes(msg.bytes()), t))
    assert len(events)==32 and round(t*rate)==180000
    x = p(events, duration=3.75, sample_rate=rate, buffer_size=size).T.astype(float)
    assert np.isfinite(x).all() and .001 < np.max(abs(x)) < 1
    x[-960:] *= np.linspace(1,0,960)[:,None]
    return x


def build():
    write_score(dest/"Touch.mid")
    parts = {}
    for curve in curves:
        x = render(dest,curve,127)
        assert np.array_equal(x,render(dest,"Linear",512,curve)), curve
        assert all(np.std(x-y)>.0001 for y in parts.values())
        parts[curve] = x
        print(curve, "127 frames matches independently remapped input at 512 frames PASS")
    bells = [parts[name] for name in ("Hard","Soft")]
    bed = np.zeros_like(bells[0])
    for stem in ("Sub","Chords","Air","Kick","Clap","Hats"):
        sr,pcm = wavfile.read(root/"atlanta"/f"{stem}.wav")
        assert sr==rate and pcm.dtype==np.int32
        bed += pcm[180000:360000].astype(float)/2147483647
    bed[:96] *= np.linspace(0,1,96)[:,None]
    bed[-960:] *= np.linspace(1,0,960)[:,None]
    gain = .45/max(np.max(abs(x)) for x in bells)
    for title, clips in (("Bells",bells), ("Beat",[bed+gain*x for x in bells])):
        export(dest,"Touch-"+title,("Hard "+title,"Soft "+title),*compare(clips))
    with ZipFile(root/"Bentriarch-Touch.zip","w",ZIP_DEFLATED) as z:
        for name in curves:
            z.write(dest/f"Glass {name}.vstpreset",f"Glass {name}.vstpreset")
        z.write(dest/"Touch.mid","Touch.mid")
        for tag in ("Beat","Bells"):
            for suffix in (".wav","-ABX.html"):
                item = root/("Touch-"+tag+suffix)
                z.write(item,item.name)
        z.writestr("Play.txt","""Touch | Bentriarch 0.39 | 128 BPM
Open a Glass preset on a fresh instance. Loading replaces pattern slots.
Play Touch.mid from the start and change Mod > Key curve. Velocity opens
the filter. Linear preserves the performance, Base adds a gentle S curve,
Hard needs a firmer strike and Soft lifts light notes. These are software
response laws. No hardware audio or measured Moog curves are included.
The WAVs start on Hard and switch to Soft after two bars at 3.75 seconds.
The HTML files are blind listening tests that work offline.
""")


def replay():
    with TemporaryDirectory() as work:
        folder=Path(work)
        with ZipFile(root/"Bentriarch-Touch.zip") as z:
            assert z.testzip() is None and len(z.namelist())==10
            assert all(Path(name).name==name for name in z.namelist())
            z.extractall(folder)
        for title in ("Beat","Bells"):
            sr,x=wavfile.read(folder/f"Touch-{title}.wav")
            assert sr==48000 and x.shape==(360000,2)
            pair=np.split(x.astype(float)/32767,2)
            html,_=player([pair])
            assert html==(folder/f"Touch-{title}-ABX.html").read_text()
            levels=[measure(a) for a in pair]
            assert abs(levels[0][0]-levels[1][0])<.1 and max(m[1] for m in levels)<-1
            print(title,"PCM16 blind file and level match PASS",levels)
        for i, name in enumerate(("Hard","Soft")):
            y=render(folder,name,256)
            gain=np.sum(y*pair[i])/np.sum(y*y)
            assert gain>0 and np.max(abs(gain*y-pair[i]))<.51/32767
        print("Preset and MIDI replay at 256 frames within PCM16 rounding PASS")


if __name__ == "__main__":
    if "--replay" not in sys.argv:
        build()
    replay()
