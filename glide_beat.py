"""Two-bar legato 808 gesture. Change only the glide type, then match mixes."""
from pathlib import Path
import sys
import mido
from pedalboard import load_plugin
from anchor_beat import mix_bass, np, rate, root, wavfile

plugin = Path(sys.argv[1]).resolve()
dest = root/"glide"
dest.mkdir(exist_ok=True)
mid = mido.MidiFile(ticks_per_beat=480)
track = mid.add_track()
track.append(mido.MetaMessage("set_tempo", tempo=mido.bpm2tempo(128)))
# Times in sixteenth notes. Overlap a short upper key with a held bass note.
events = []
for note, start, stop in ((30,0,8.5),(42,3,5),(30,10,12.5),(42,13,15.8),
                          (30,14,15.5),(30,16,21),(37,17,19),(33,22,24.5),
                          (31,26,31),(43,27,28.5),(30,30,31.75)):
    events.extend([(int(120*start),"note_on",note),(int(120*stop),"note_off",note)])
last = 0
for at, kind, key in sorted(events):
    track.append(mido.Message(kind, note=key, velocity=100, time=at-last))
    last = at
mid.save(dest/"Slides.mid")
t, midi = 0., []
for msg in mid:
    t += msg.time
    if not msg.is_meta:
        midi.append((bytes(msg.bytes()),t))
bass = []
for shape in ("Fixed rate","Exponential"):
    p = load_plugin(str(plugin))
    p.load_preset(str(plugin.parent/"Factory sounds"/"Wide Body 808.vstpreset"))
    assert p.voice_mode == "Mono" and p.legato_glide
    p.glide_type, p.glide, p.gated_glide = shape, 185., True
    x = p(midi, duration=3.75, sample_rate=rate, buffer_size=127).T
    assert np.isfinite(x).all() and .01 < np.max(abs(x)) < 1.
    bass.append(x)
assert np.array_equal(bass[0][:16000],bass[1][:16000])
assert np.std(bass[0]-bass[1]) > .005
pair, metrics = mix_bass(bass)
for name,x,(i,peak) in zip(("Rate","Exponential"),pair,metrics):
    print(name,i,"LUFS",peak,"dBTP")
    wavfile.write(dest/f"{name}.wav",rate,x.astype("<f4"))
wavfile.write(root/"Glide-Beat.wav",rate,np.rint(np.concatenate(pair)*32767).astype("<i2"))
