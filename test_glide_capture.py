"""Verify Glide.mid and the analyzer through the released VST3."""
import mido
from pathlib import Path
from scipy.signal import resample_poly
from pedalboard import load_plugin
import sys
from glide_capture import np, measure, wavfile

events = []
time = 0.
for msg in mido.MidiFile("build/Reference/Glide.mid"):
    time += msg.time
    if not msg.is_meta:
        events.append((bytes(msg.bytes()),time))
assert abs(time-11) < .001
folder = Path("build/glide")
folder.mkdir(exist_ok=True)
for mode,ratio,shape in (("Fixed rate",.5,.5),("Fixed time",1,.5),("Exponential",1,.27)):
    p = load_plugin(str(Path(sys.argv[1]).resolve()))
    p.voice_mode, p.wave, p.detune = "Mono", "Triangle", 0.
    p.amp_sustain, p.cutoff = 1., 16000.
    p.glide_type, p.legato_glide, p.glide = mode, True, 550.
    for i in range(1,5):
        setattr(p,f"osc_{i}_level",.5 if i == 1 else 0.)
    x = p(events, duration=time, sample_rate=48000, buffer_size=127)[0]
    path = folder/(mode+".wav")
    wavfile.write(path,48000,x)
    times = measure(*wavfile.read(path))
    span = times[:,2]-times[:,0]
    measured = np.mean(span[2:])/np.mean(span[:2])
    midpoint = (times[:,1]-times[:,0])/span
    print(mode, "10/50/90% ms", times.round(2), "ratio", measured.round(3),
          "midpoint fractions", midpoint.round(3),flush=True)
    assert abs(measured-ratio) < .04 and np.max(abs(midpoint-shape)) < .04
    assert abs(span[0]-span[1]) < 5 and abs(span[2]-span[3]) < 5
    for sr in (44100,96000):
        # scipy reads PCM24 as left-justified int32. Test analysis at both rates.
        resampled = resample_poly(x,sr,48000)
        pcm = np.rint(resampled*2**23).astype("int32")*256
        err = np.max(abs(times-measure(sr,pcm)))
        assert err < .1
        print(mode,sr,"resampled PCM24 maximum difference",round(err,5),"ms")
    for bad in (x[:300000], np.roll(x,-48000), np.clip(x*100,-1,1), np.zeros_like(x)):
        try:
            measure(48000,bad)
        except ValueError:
            continue
        raise AssertionError("Invalid recording accepted")
    print(mode,"duration ratio, direction, shape and bad input checks PASS",flush=True)
