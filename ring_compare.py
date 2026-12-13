"""A/B the utility multiplier alone using a bright variation on Glass Alloy."""
from pathlib import Path
import sys

import mido
from pedalboard import load_plugin
from rack_compare import compare, np, rate, root, wavfile

plugin = Path(sys.argv[1]).resolve()
folder = plugin.parent/"Factory sounds"
events = []
t = 0.
for m in mido.MidiFile(folder/"Glass Alloy.mid"):
    t += m.time
    if t >= 3.75:
        break
    if not m.is_meta:
        events.append((bytes(m.bytes()), t))
assert events
clips = []
for enabled in (False, True):
    p = load_plugin(str(plugin))
    p.load_preset(str(folder/"Glass Alloy.vstpreset"))
    # Isolate the bright pair after the filter, retaining the Glass amp
    # envelope, timing and ping-pong delay. Mirror the connection on the right.
    p.osc_2_waveform = "Saw"
    p.osc_3_waveform = "Square"
    p.attenuator_1_audio_out = "VCA 1"
    p.route_1_input = "Osc 2"
    p.route_1_control = "Osc 3"
    p.route_1_audio_out = "VCA 2"
    p.utility_oversampling = enabled
    x = p(events, duration=3.75, sample_rate=rate, buffer_size=127).T.copy()
    assert x.shape == (180000, 2) and np.isfinite(x).all()
    x[-2400:] *= np.linspace(1, 0, 2400)[:, None]
    clips.append(x)
pair, metrics = compare(clips)
for i, (audio, (lufs, peak)) in enumerate(zip(pair, metrics)):
    mode = "4x" if i else "1x"
    print(f"{i*3.75:.2f}s Glass Alloy saw x square {mode} {lufs:.2f} LUFS {peak:.2f} dBTP")
    wavfile.write(root/f"Ring-{mode}.wav", rate, audio.astype("float32"))
wavfile.write(root/"Ring-Bells.wav",rate,np.rint(np.concatenate(pair)*32767).astype("<i2"))
