"""Two bars with identical wheel gestures on two pitch ranges at 128 BPM."""
from pathlib import Path
import sys
import mido
from pedalboard import load_plugin
from anchor_beat import mix_bass, np, rate, root
from phrase_compare import phrase, export
from rack_compare import compare

bundle = Path(sys.argv[1]).resolve()
dest = root/"bend"
dest.mkdir(exist_ok=True)
path = dest/"Bend.mid"
phrase(path, ((30,0,6.9),(30,7,9.75),(37,10,11.75),(33,13,15.5),
              (30,16,21.8),(42,22,24.8),(33,26,27.75),(30,28,31.9)))
mid = mido.MidiFile(path)
ticks, merged = 0,[]
for msg in mid.tracks[0]:
    ticks += msg.time
    if msg.type!="end_of_track":
        merged.append((ticks,msg))
for start,turn,end,amount in [(4,5,6.5,8191),(10,11,11.6,-4096),
                              (19,20.5,21.6,4779),(22,23,24.7,-8192),
                              (29.25,30.5,31.8,8191)]:
    for at in range(round(120*start),round(120*end)+1,5):
        fraction = min((at/120-start)/(turn-start),(end-at/120)/(end-turn))
        merged.append((at,mido.Message("pitchwheel",pitch=round(fraction*amount))))
    merged.append((round(120*end),mido.Message("pitchwheel",pitch=0)))
mid.tracks[0].clear()
last=0
for at,msg in sorted(merged,key=lambda t:t[0]):
    mid.tracks[0].append(msg.copy(time=at-last))
    last=at
mid.save(path)
t,events=0.,[]
for msg in mido.MidiFile(path):
    t+=msg.time
    if not msg.is_meta:
        events.append((bytes(msg.bytes()),t))
bass=[]
for span in (2,12):
    p=load_plugin(str(bundle))
    p.load_preset(str(bundle.parent/"Factory sounds"/"Wide Body 808.vstpreset"))
    p.pitch_bend_range=f"{span} st"
    x=p(events,duration=3.75,sample_rate=rate,buffer_size=127).T.copy()
    assert np.isfinite(x).all() and .01<np.max(abs(x))<1
    x[-960:]*=np.linspace(1,0,960)[:,None]
    bass.append(x)
assert np.array_equal(bass[0][:22000],bass[1][:22000])
assert np.std(bass[0][24000:30000]-bass[1][24000:30000])>.005
print("128 BPM Wide Body 808, 2 then 12 semitones, identical MIDI and onset PASS")
export(dest,"Bend-Solo",("Two solo","Octave solo"),*compare(bass))
export(dest,"Bend-Beat",("Two mix","Octave mix"),*mix_bass(bass))
