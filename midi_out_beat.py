"""Turn actual VST3 output into a reusable loop and revoice it in a trap mix."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import sys
import mido
from pedalboard import load_plugin
from anchor_beat import mix_bass
from phrase_compare import export
from rack_compare import compare, root, rate, np

plugin = Path(sys.argv[1]).resolve()
dest = root / "midi-out"
dest.mkdir(exist_ok=True)
assert rate == 48000


def capture(name, length):
    rows = np.loadtxt(root/"independent"/(name+"-out.csv"), delimiter=",", dtype=int)
    expected = []
    if name == "Underpass":
        for step, pitch, tied in [(0,30,7),(10,30,1),(13,42,0),(14,30,1),
                                  (16,30,3),(22,33,1),(26,31,1),(28,30,2)]:
            expected.append((step*5625,pitch,100))
            expected.append(((step+tied+.86)*5625,pitch,0))
    else:
        for step, pitch in enumerate([48,55,60,69,48,72,57,64,48,55,60,66,57,60,72,69]):
            repeats = 2 if step == 11 else 1
            for j in range(repeats):
                expected.append(((step+j/repeats)*5625,pitch,100))
                expected.append(((step+(j+.64)/repeats)*5625,pitch,0))
    assert np.array_equal(rows[:,1:], np.array(expected)[:,1:])
    assert np.max(abs(rows[:,0]-np.array(expected)[:,0])) <= 1
    mid = mido.MidiFile(ticks_per_beat=22500)  # one tick per sample at 128 BPM
    track = mid.add_track()
    track.append(mido.MetaMessage("set_tempo", tempo=mido.bpm2tempo(128)))
    last = 0
    for pos, note, vel in rows.tolist():
        track.append(mido.Message("note_on" if vel else "note_off", note=note,
                                  velocity=vel, time=pos-last))
        last = pos
    track.append(mido.MetaMessage("end_of_track", time=length-last))
    path = dest/(name+".mid")
    mid.save(path)
    events, t = [], 0.
    for msg in mido.MidiFile(path):
        t += msg.time
        if not msg.is_meta:
            events.append((bytes(msg.bytes()),t))
    assert round(t*rate) == length
    assert [(round(t*rate),m[1],m[2]) for m,t in events] == list(map(tuple,rows))
    print(name, len(events)//2, "notes, MIDI round trip exact, timing within one sample")
    return events


events = capture("Underpass", 180000)
capture("Afterglow", 90000)
names = ["Weight 808","Wide Body 808"]
parts = []
for name in names:
    preset = plugin.parent/"Factory sounds"/(name+".vstpreset")
    def render(block):
        p = load_plugin(str(plugin))
        p.load_preset(str(preset))
        assert not p.send_keys and not p.send_arp_seq and not p.arpeggiator
        return p(events, duration=3.75, sample_rate=rate, buffer_size=block).T
    x = render(127)
    assert np.isfinite(x).all() and np.array_equal(x,render(512))
    parts.append(x.astype(float))
assert np.max(abs(parts[0]-parts[1])) > .001
export(dest, "Relay-Beat", names, *mix_bass(parts))
for x in parts:
    x[-960:] *= np.linspace(1,0,960)[:,None]
export(dest, "Relay-Bass", [n+" solo" for n in names], *compare(parts))
with ZipFile(root/"Bentriarch-Relay.zip","w",ZIP_DEFLATED) as z:
    for name in ("Underpass","Afterglow"):
        z.write(dest/(name+".mid"), name+".mid")
        z.write(root/"independent"/(name+".vstpreset"),name+".vstpreset")
    for name in names:
        z.write(plugin.parent/"Factory sounds"/(name+".vstpreset"),name+".vstpreset")
    for tag in ("Beat","Bass"):
        for suffix in (".wav","-ABX.html"):
            item = root/("Relay-"+tag+suffix)
            z.write(item,item.name)
    z.writestr("Play.txt","""Relay | Bentriarch 0.38 | 128 BPM
The bass switches from Weight 808 to Wide Body 808 at 3.75 seconds.
Both play the same captured MIDI. The beat adds the same backing track.
For MIDI playback load either 808 on a fresh instance and play Underpass.mid.
For live routing load Underpass on a separate fresh source, select CV only
in Arp, enable Send arp / seq in I/O and route MIDI to the 808 receiver.
Avoid a return route. Preset loading replaces sequence slots.
Afterglow is a second pattern with a doubled hit. Its source starts in CV
only mode. Enable Send arp / seq or play its MIDI on a separate instrument.
All sounds are software. No hardware reference was used.
""")
