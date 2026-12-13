"""Two 128 BPM performances featuring independent patterns in the loaded VST3."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED

import numpy as np
from pedalboard import load_plugin

from phrase_compare import phrase, export
from rack_compare import compare, measure, rate, root, wavfile

dest = root/"independent"
plugin = str(Path(sys.argv[1]).resolve())
lead = phrase(dest/"Underpass.mid", [
    (66,2,4.75),(69,5,6.5),(68,7,7.85),(61,8,9.5),(66,11,12.5),
    (61,14.5,15.75),(66,17,18.75),(73,19,21.5),(69,23,24.5),
    (67,26.25,27.75),(66,29,31.5)])
pad = phrase(dest/"Afterglow.mid", [
    (note,bar,bar+14.75) for bar,chord in
    [(0,(54,61,66,69)),(16,(54,61,67,69))] for note in chord])


def render(name,midi,run):
    p = load_plugin(plugin)
    p.load_preset(str((dest/f"{name}.vstpreset").resolve()))
    assert p.sequence_keyboard=="Independent" and p.pattern=="Sequence 1"
    assert p.pattern_cv_only == (name=="Afterglow")
    p.arpeggiator=run
    state = p.raw_state
    x = p(midi,duration=3.75,sample_rate=rate,buffer_size=127).T
    other = load_plugin(plugin)
    other.raw_state=state
    y = other(midi,duration=3.75,sample_rate=rate,buffer_size=512).T
    assert np.array_equal(x,y) and np.isfinite(x).all()
    assert .001 < np.std(x) and np.max(abs(x)) < 1
    return x.astype(float)


bass = render("Underpass",[],True)
overlay = render("Underpass",lead,True)
plain = render("Afterglow",pad,False)
motion = render("Afterglow",pad,True)
assert np.array_equal(bass[:11250],overlay[:11250])
assert np.std(overlay-bass)>.001 and np.std(motion-plain)>.001
for t,expected in ((.3,370),(.61,440)):
    chunk = overlay[round(rate*t):round(rate*(t+.18)),0]
    spectrum = abs(np.fft.rfft(chunk*np.hanning(len(chunk)),rate))
    low = np.argmax(spectrum[30:65])+30
    high = np.argmax(spectrum[230:600])+230
    assert abs(low-46)<=1 and abs(high-expected)<=3
    print(t,"s independent fundamental and melody",low,high,"Hz")
print("Both patches reloaded, 127/512 frames identical. Live entrance and CV change PASS")
bed = np.zeros_like(bass)
for name in ("Bell","Air","Kick","Clap","Hats"):
    sr,x = wavfile.read(root/"atlanta"/f"{name}.wav")
    assert sr == rate and x.shape==(1440000,2) and x.dtype == np.int32
    bed += x[180000:360000].astype(float)/2147483647
duck = np.ones((180000,1))
for hit in (0,10,13,16,22,28):
    start = hit*5625
    duck[start:start+16000,0] *= 1-.83*np.exp(-23*np.arange(16000)/rate)

for group,level in [((bass,overlay),.52),((plain,motion),.29)]:
    gain = level/max(np.max(abs(x)) for x in group)
    for x in group:
        x *= gain
for x in (bed,bass,overlay,plain,motion):
    x[:96] *= np.linspace(0,1,96)[:,None]
    x[-960:] *= np.linspace(1,0,960)[:,None]
bass *= duck
overlay *= duck
for tag,labels,clips in (
        ("Keys",("Bass","Bass with lead"),[bass,overlay]),
        ("CV",("Pad","Moving pad"),[plain,motion]),
        ("Beat",("Sequence","Play along"),[bed+motion+x for x in (bass,overlay)]),
        ("Motion",("Fixed","Modulated"),[bed+overlay+x for x in (plain,motion)])):
    export(dest,"Independent-"+tag,labels,*compare(clips))

stems = {"Drums and bells":bed,"Sequence":bass,"Sequence with lead":overlay,
         "Chords":plain,"Chords with CV":motion}
peak = max(measure(x)[1] for x in [*stems.values(),
           *(bed+b+p for b in (bass,overlay) for p in (plain,motion))])
gain = 10**((-6-peak)/20)
for name,x in stems.items():
    wavfile.write(dest/f"Stem {name}.wav",rate,(gain*x).astype("<f4"))
for b in ("Sequence","Sequence with lead"):
    for p in ("Chords","Chords with CV"):
        mix = sum(wavfile.read(dest/f"Stem {n}.wav")[1] for n in ("Drums and bells",b,p))
        value = measure(mix)[1]
        assert value < -5.8
        print(b,"+",p,value,"dBTP")

readme = """Bentriarch 0.32 | Independent patterns | 128 BPM | 48 kHz

Start with Independent-Beat.wav. At 3.75 seconds the same bass sequence
continues under a live lead part. Independent-Keys.wav isolates the synth.
Independent-Motion.wav switches on the pad's programmed filter movement
at 3.75 seconds. Independent-CV.wav isolates that change. The four ABX
pages run offline. Each pair is matched for integrated loudness.

To mix the stems, line up Drums and bells, one Sequence stem and one Chords
stem at bar one. All five stem files are two bars long and share a fixed gain.
The Sequence stems include kick ducking. The synth presets render without it.

To play the parts, use two new Bentriarch instances. Loading a preset
replaces saved sequences on that instance. Set your DAW to 128 BPM.

Underpass.vstpreset stores a two-bar bass sequence in slot 1. It starts
when the plugin processes audio. Play the higher keys over it or import
Underpass.mid on that instrument track. The four oscillators share a
single pair of filters and envelopes. Try holding a key as the bass changes.

Afterglow.vstpreset stores one bar of modulation in slot 1. CV only is on.
Play a chord or use Afterglow.mid to hear the pad. Turn Run off to bypass
the modulation sequence. The Step gate and Step pitch routes are on
CV > More routes. Turning CV only off adds the actual sequence notes.

Both patches use Independent keyboard mode and 128 BPM internal timing.
There is no DAW start-position chase. Use Run to stop or restart a pattern
and cycle Run after All Notes Off. A fresh render starts at step one.
Use the stems for exact alignment. FL Studio testing is pending.
"""
archive = root/"Bentriarch-Independent.zip"
with ZipFile(archive,"w",ZIP_DEFLATED) as z:
    z.writestr("Read me.txt",readme)
    for name in stems:
        file = dest/f"Stem {name}.wav"
        z.write(file,file.name)
    for name in ("Underpass","Afterglow"):
        for ext in ("mid","vstpreset"):
            file = dest/f"{name}.{ext}"
            z.write(file,file.name)
    for tag in ("Keys","CV","Beat","Motion"):
        for suffix in (".wav","-ABX.html"):
            file = root/f"Independent-{tag}{suffix}"
            z.write(file,file.name)
with ZipFile(archive) as z:
    assert z.testzip() is None and len(z.namelist()) == 18
