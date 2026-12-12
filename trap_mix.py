"""Build the 144 BPM F minor audition after running PluginCheck with trap."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import numpy as np
from scipy import signal
from scipy.io import wavfile

root = Path("build/trap")
rate, step = 48000, 5000
rng = np.random.default_rng(144)


def load(name):
    a = np.fromfile(root / (name + ".f32"), dtype="<f4").reshape(-1, 2).astype(float)
    assert np.isfinite(a).all() and .001 < abs(a).max() < 1
    return a / abs(a).max()


bass, glass, dusk = map(load, ["808", "Glass", "Dusk"])
assert np.array_equal(bass[:, 0], bass[:, 1])
assert not np.any(bass[-rate:])
assert not np.any(dusk[-rate:])


def fundamental(begin, end):
    x = bass[int(begin * step):int(end * step), 0]
    freqs = np.fft.rfftfreq(262144, 1 / rate)
    spectrum = abs(np.fft.rfft(x * np.hanning(len(x)), n=262144))
    return freqs[spectrum.argmax()]


for begin, end, key in [(1, 5, 29), (14, 14.7, 41), (17, 20, 25), (49, 53, 24)]:
    hz = fundamental(begin, end)
    expected = 440 * 2 ** ((key - 69) / 12)
    print(f"MIDI {key} at step {begin}: {hz:.2f} Hz, target {expected:.2f} Hz")
    assert abs(hz - expected) < 1.5
print("Mono sub, octave slide landing and bass/pad release PASS")

drums = np.zeros_like(bass)
duck = np.ones((len(bass), 1))


def hit(pos, x, pan=0):
    at = round(pos * step)
    drums[at:at+len(x)] += x[:, None] * np.sqrt([1-pan, 1+pan])


def noise(t, low, high):
    sos = signal.butter(3, [low, high], btype="bandpass", fs=rate, output="sos")
    return signal.sosfilt(sos, rng.standard_normal(len(t)))


def kick(pos):
    t = np.arange(14400) / rate
    phase = 2*np.pi*(51*t + 3.8*(1-np.exp(-t*55)))
    wave = np.sin(phase)*np.exp(-t*17) + .13*noise(t, 1500, 7500)*np.exp(-t*350)
    hit(pos, .64*np.tanh(1.65*wave))
    i = round(pos*step)
    duck[i:i+len(t), 0] *= 1-.78*np.exp(-t*22)


def hat(pos, strength, decay=.026):
    t = np.arange(int(rate*decay*6))/rate
    metal = sum(np.sign(np.sin(2*np.pi*f*t)) for f in (5317, 7193, 8261))
    hit(pos, strength*np.exp(-t/decay)*(noise(t, 7200, 16100)+.1*metal), rng.uniform(-.38,.38))


def clap(pos):
    t = np.arange(14400)/rate
    for j in range(3):
        hit(pos+.096*j, .16*noise(t, 1050, 8600)*np.exp(-t/(.015 if j<2 else .06)), (j-1)*.32)
    hit(pos, .26*np.sin(2*np.pi*191*t)*np.exp(-t*32))


for bar in range(8):
    b = bar*16
    if bar != 4:
        for j in ([0, 7, 10], [0, 6, 10], [0, 9, 14], [0, 7, 11])[bar%4]:
            kick(b+j)
    else:
        kick(b+10)
    clap(b+8)
    if bar in (1, 6):
        clap(b+15.5)
    for j in range(0,16,2):
        if bar == 4 and j < 8:
            continue
        hat(b+j+.055*(j%4==2), .077 if j%4==0 else .047)
    if bar in (0,2,5,6):
        hat(b+6, .058, .115)
    for j in range(6 if bar%2 else 3):
        hat(b+13+j/3, .025+.008*j, .011)

free, locked = [load(name)[:32*step].copy() for name in ("Free", "Locked")]
assert np.mean((free-locked)**2) > .001
for take in (free, locked):
    take[-1800:] *= np.linspace(1, 0, 1800)[:, None]
    take /= np.sqrt(np.mean(take**2))
comparison = np.concatenate([free, np.zeros((12000, 2)), locked])
parts = {"808": bass, "Glass": glass, "Dusk": dusk, "Drums": drums/abs(drums).max()}
mix = .65*bass*duck + .24*glass + .16*dusk + drums
mix = np.tanh(mix*1.12)
mix[-4800:] *= np.linspace(1, 0, 4800)[:, None]
parts["Night Shift"] = mix
parts["Sync comparison"] = comparison
for name, data in parts.items():
    peak = abs(signal.resample_poly(data, 4, 1, axis=0)).max()
    data = .86*data/peak
    wavfile.write(root/(name+".wav"), rate, np.rint(data*2147483647).astype(np.int32))
    print(f"{name}: {len(data)/rate:.2f}s, RMS {20*np.log10(np.mean(data**2)**.5):.1f} dBFS")
(root/"Read me.txt").write_text("""Night Shift / 144 BPM / F minor / 8 bars plus two seconds of release
Play Night Shift.wav for the mix. Align 808, Glass, Dusk and Drums at the same start time.
Sync comparison.wav plays two bars twice at matched RMS. First free, then locked at 3.58 s.
Both use the 808 recipe with oscillator 2 set to 4 ft, +480 cents and 80% level. Enable 1 to 2 for the second take.
808, Glass and Dusk use Bentriarch 0.13. The drums are synthesized separately.
The MIDI files contain the three synth parts. Use one reset VST3 instance per part.
The text recipes list host parameter settings in native units, with levels and depths expressed as fractions.
The stems are individually normalized. The mix also ducks the sub under the kick and uses soft saturation.
""")
with ZipFile("build/Bentriarch-Trap.zip", "w", ZIP_DEFLATED) as z:
    for f in sorted(root.iterdir()):
        if f.suffix in (".wav", ".mid", ".txt"):
            z.write(f, f.name)
