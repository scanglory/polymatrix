"""Compare divisions in a VST3 arpeggio driven by 128 BPM external pulses."""
from pathlib import Path
import subprocess
import sys
from zipfile import ZipFile, ZIP_DEFLATED

import mido
from phrase_compare import export
from rack_compare import compare, measure, np, rate, root, wavfile

dest = root/"clock"
dest.mkdir(exist_ok=True)
# At 128 BPM there are exactly 22500 samples per quarter. Using that
# resolution preserves the 1600 sample gap between the two chords.
mid = mido.MidiFile(ticks_per_beat=22500)
track = mid.add_track()
track.append(mido.MetaMessage("set_tempo",tempo=mido.bpm2tempo(128)))
for bar, keys in enumerate(((54,61,66,69),(54,61,67,69))):
    for i,key in enumerate(keys):
        track.append(mido.Message("note_on",note=key,velocity=114,time=1600 if bar and not i else 0))
    for i,key in enumerate(keys):
        track.append(mido.Message("note_off",note=key,velocity=0,time=88400 if not i else 0))
mid.save(dest/"Clock-Chords.mid")
pulses = np.zeros((180000,2), dtype=np.float32)
pulses[:,0] = .75*((np.arange(180000)*2)%1875 < 96)
assert np.count_nonzero(np.diff(pulses[:,0],prepend=0)>0) == 192
wavfile.write(dest/"Clock-24PPQN.wav",rate,pulses.astype("<f4"))
host = root/"PluginCheck_artefacts/Release/PluginCheck"
result = subprocess.run([host, Path(sys.argv[1]).resolve(), "pulse-demo"],
                        check=True, text=True, stdout=subprocess.PIPE)
for line in result.stdout.splitlines():
    if line.startswith(("Found Bentriarch", "128 BPM")):
        print(line)
names = ("Sixteenth", "Triplet")
pads = [np.fromfile(dest/f"{name}.f32", dtype="<f4").reshape(-1,2) for name in names]
for pad in pads:
    assert pad.shape == (180000,2) and np.isfinite(pad).all()
    assert .001 < np.std(pad) and np.max(abs(pad)) < 1
assert np.std(pads[0]-pads[1]) > .005
bed = np.zeros_like(pads[0],dtype=float)
for stem in ("Sub","Bell","Air","Kick","Clap","Hats"):
    sr,pcm = wavfile.read(root/"atlanta"/f"{stem}.wav")
    assert sr == rate and pcm.dtype == np.int32 and pcm.shape == (1440000,2)
    bed += pcm[180000:360000].astype(float)/2147483647
gain = .4/max(np.max(abs(x)) for x in pads)
# Give producers aligned WAVs even when the host has no instrument input.
stems = [bed.copy(), *(gain*x for x in pads)]
for x in stems:
    x[:96] *= np.linspace(0,1,96)[:,None]
    x[-960:] *= np.linspace(1,0,960)[:,None]
max_peak = max(measure(x)[1] for x in [*stems, *(stems[0]+s for s in stems[1:])])
stem_gain = 10**((-6-max_peak)/20)
for name,x in zip(("Backing",*names),stems):
    x *= stem_gain
    assert np.max(abs(x)) < 1
    wavfile.write(dest/f"Stem {name}.wav",rate,x.astype("<f4"))
for tag,clips in (("Beat",[bed+gain*x for x in pads]),("Solo",pads)):
    for clip in clips:
        clip[:96] *= np.linspace(0,1,96)[:,None]
        clip[-960:] *= np.linspace(1,0,960)[:,None]
    export(dest,"Clock-"+tag,[tag+" "+label for label in names],*compare(clips))

readme = """Bentriarch 0.31 | Clock study | 128 BPM | 48 kHz

Start with Clock-Beat.wav. At 3.75 seconds the arpeggio switches from
sixteenths to eighth-note triplets. Clock-Solo.wav isolates the synth.
Both pairs have matched loudness. Open either ABX page offline to listen blind.

To arrange the audio, set your session to 128 BPM. Align Stem Backing with
either Stem Sixteenth or Stem Triplet on the same downbeat. Use just one
synth stem at a time. The files share a common gain and last two bars.

To play the synth, use the Bentriarch 0.31 Apple Silicon VST3 in a host
that supports audio input to instruments. Load one of the two VST3 presets.
Put Clock-Chords.mid on the instrument track. Route Clock-24PPQN.wav to the
instrument's left input at unity, aligned with the MIDI. Send the pulse
track only to the instrument. Keep it out of the master mix. Disable fades,
time stretching and effects on that track. Both presets expect this signal.

If the input is unavailable, choose Internal under CV > More routes > Step
clock and use the host tempo. This will change the timing source. The stems
let you hear the original result in any DAW. FL Studio testing is pending.
"""
archive = root/"Bentriarch-Clock.zip"
with ZipFile(archive,"w",ZIP_DEFLATED) as z:
    z.writestr("Read me.txt",readme)
    for filename in ("Clock-Chords.mid","Clock-24PPQN.wav",
                     "Clock Sixteenth.vstpreset","Clock Triplet.vstpreset",
                     "Stem Backing.wav","Stem Sixteenth.wav","Stem Triplet.wav"):
        z.write(dest/filename,filename)
    for tag in ("Beat","Solo"):
        for suffix in (".wav","-ABX.html"):
            path = root/f"Clock-{tag}{suffix}"
            z.write(path,path.name)
with ZipFile(archive) as z:
    assert z.testzip() is None and len(z.namelist()) == 12
    for name in names:
        mix = sum(wavfile.read(dest/f"Stem {stem}.wav")[1].astype(float)
                  for stem in ("Backing",name))
        peak = measure(mix)[1]
        assert peak < -5.8
        print(name, "combined stems", peak, "dBTP")
        reference = wavfile.read(dest/f"Beat {name}.wav")[1].astype(float)
        scale = np.sum(mix*reference)/np.sum(mix*mix)
        residual = np.max(abs(reference-scale*mix))
        assert residual < 1.e-6
        print(name, "stem reconstruction after fixed gain, maximum error", residual)
