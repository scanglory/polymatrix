"""Mix the original 128 BPM After Hours sample from PluginCheck atlanta."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import numpy as np
from scipy import signal
from scipy.io import wavfile

root = Path('build/atlanta')
rate, step, frames = 48000, 5625, 1440000
rng = np.random.default_rng(303)
pi = np.pi


def norm(x):
    assert np.isfinite(x).all() and np.max(abs(x)) > 1e-5
    return x / np.max(abs(x))


def part(name):
    x = np.fromfile(root/(name+'.f32'), dtype='<f4').reshape(frames, 2)
    return norm(x.astype(float))


def band(x, lo, hi):
    return signal.sosfilt(signal.butter(3, [lo, hi], btype='bandpass',
                                      fs=rate, output='sos'), x, axis=0)


def space(x, decay, wet):
    t = np.arange(int(decay*rate))/rate
    y = x.copy()
    for ch in range(2):
        ir = band(rng.normal(size=len(t)), 380, 6200)*np.exp(-6*t/decay)
        ir[:1650] = 0
        ir /= np.linalg.norm(ir)
        y[:, ch] += wet*signal.fftconvolve(x[:, ch], ir)[:frames]
    return norm(y)


bass = part('808')
assert np.array_equal(bass[:, 0], bass[:, 1])
assert not np.any(bass[:32*step])
glass = space(band(part('Glass'), 270, 7500), 3.1, .48)
pad = space(band(part('Dusk'), 160, 3200), 2.5, .35)
haze = space(band(part('Haze'), 320, 4500), 3.8, .73)
# Swells built from the tail of the first bell.
swell = glass[:7*step][::-1].copy()*np.linspace(0, 1, 7*step)[:, None]
swell[-500:] *= np.linspace(1, 0, 500)[:, None]
for end in (32, 96, 160, 224):
    glass[(end-7)*step:end*step] += .65*swell
kick, snare, hats = [np.zeros_like(bass) for _ in range(3)]
duck = np.ones((frames, 1))


def strike(track, at, wave, pan=0):
    i = round(at*step)
    n = min(len(wave), frames-i)
    track[i:i+n] += wave[:n, None]*np.sqrt([1-pan, 1+pan])


def hat(pos, gain, stretch=1, length=.023):
    t = np.arange(round(6*length*rate))/rate
    metal = sum(np.sign(np.sin(2*pi*f*stretch*t)) for f in (4307, 6799, 8371))
    x = band(rng.normal(size=len(t)) + .25*metal, 6100*stretch, 16500)
    strike(hats, pos, gain*x*np.exp(-t/length), rng.uniform(-.35, .35))


for bar in range(2, 16):
    p = 16*bar
    hits = ((0, 10, 13), (0, 6, 12), (0, 10), (0, 7, 11))[(bar-2)%4]
    if bar == 9:
        hits = (0,)
    if bar == 10:
        hits = (10, 13)
    for j in hits:
        t = np.arange(16000)/rate
        x = np.sin(2*pi*(48*t + 4.1*(1-np.exp(-54*t))))*np.exp(-16*t)
        x += .21*band(rng.normal(size=len(t)), 950, 6900)*np.exp(-330*t)
        strike(kick, p+j, np.tanh(1.8*x))
        i = (p+j)*step
        duck[i:i+len(t), 0] *= 1-.83*np.exp(-t*23)
    if bar == 9:
        continue
    t = np.arange(16500)/rate
    strike(snare, p+8.035, .7*np.sin(2*pi*186*t)*np.exp(-38*t))
    for j in range(3):
        x = band(rng.normal(size=len(t)), 850, 9700)*np.exp(-t/(.012 if j<2 else .066))
        strike(snare, p+8+.073*j, .56*x, .19*(j-1))
    for j in range(0, 16, 2):
        if (bar == 10 and j < 8) or (bar == 15 and j >= 12):
            continue
        hat(p+j+(.065 if j%4 else 0), .66 if j%4 else 1)
    if bar%4 == 2:
        hat(p+6.04, .57, .88, .125)
    if bar%4 == 3:
        for j in range(6):
            hat(p+4+j/3, .48+j*.07, 1.16-j*.08, .012)
    if bar%4 == 0:
        for j in range(6):
            hat(p+13+j/2, .52+.06*j, .7+.06*j, .014)
for j in range(6):
    hat(30+j/3, .24+.14*j, .7+.1*j, .015)

stems = {'Sub': .48*bass*duck, 'Bell': .39*glass, 'Air': .26*haze,
         'Chords': .245*pad, 'Kick': .84*norm(kick), 'Clap': .80*space(snare, .65, .13),
         'Hats': .31*norm(hats)}
for x in stems.values():
    x[-9600:] *= np.linspace(1, 0, 9600)[:, None]
mix = np.tanh(1.35*sum(stems.values()))
mix *= .87/np.max(abs(signal.resample_poly(mix, 4, 1, axis=0)))
loop = mix[32*step:160*step].copy()
loop[:96] *= np.linspace(0, 1, 96)[:, None]
loop[-480:] *= np.linspace(1, 0, 480)[:, None]
for name, x in {**stems, 'After Hours': mix, 'Eight bars': loop}.items():
    assert np.isfinite(x).all() and np.max(abs(x)) < 1
    wavfile.write(root/(name+'.wav'), rate, np.rint(x*2147483647).astype(np.int32))
    print(name, len(x)/rate, 's, RMS', round(20*np.log10(np.sqrt(np.mean(x*x))), 2), 'dBFS')
(root/'Read me.txt').write_text("""After Hours | 128 BPM | F sharp minor with a flat second | 48 kHz
After Hours.wav is the 16-bar master. Eight bars.wav starts on the drop.
Align Sub, Bell, Air, Chords, Kick, Clap and Hats at bar 1. Stems include effects and bass ducking, before master saturation.
808, Glass, Haze and Dusk MIDI correspond to Sub, Bell, Air and Chords. Each has its own text settings for a fresh Bentriarch instance.
Percussion is separately synthesized. The synth parts are original Bentriarch VST3 renders.
""")
with ZipFile('build/After-Hours-128.zip', 'w', ZIP_DEFLATED) as z:
    for f in sorted(root.iterdir()):
        if f.suffix in ('.wav', '.txt', '.mid'):
            z.write(f, f.name)
