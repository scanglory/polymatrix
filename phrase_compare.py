"""Two bars of 128 BPM MIDI and loudness-matched listening exports."""
import mido
from blind_test import player
from rack_compare import np, rate, root, wavfile


def phrase(path, notes):
    mid = mido.MidiFile(ticks_per_beat=480)
    track = mid.add_track()
    track.append(mido.MetaMessage("set_tempo", tempo=mido.bpm2tempo(128)))
    events = []
    for note, start, stop in notes:
        events.extend([(int(120*start),"note_on",note),(int(120*stop),"note_off",note)])
    last = 0
    for at, kind, key in sorted(events):
        track.append(mido.Message(kind, note=key, velocity=100, time=at-last))
        last = at
    mid.save(path)
    t, midi = 0., []
    for msg in mid:
        t += msg.time
        if not msg.is_meta:
            midi.append((bytes(msg.bytes()),t))

    return midi


def export(dest, title, names, pair, metrics, *, verbose=True):
    for name,x,(i,peak) in zip(names,pair,metrics):
        if verbose:
            print(name,i,"LUFS",peak,"dBTP")
        wavfile.write(dest/f"{name}.wav",rate,x.astype("<f4"))
    wavfile.write(root/f"{title}.wav",rate,np.rint(np.concatenate(pair)*32767).astype("<i2"))
    page, key = player([pair])
    (root/f"{title}-ABX.html").write_text(page)
    if verbose:
        print("Blind test audio SHA-256",key)
    return key
