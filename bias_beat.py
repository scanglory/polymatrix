"""Inject a fixed mixer bias via Noise and compare the same 808 at matched LUFS."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
import mido
from pedalboard import load_plugin
from anchor_beat import mix_bass
from blind_test import player
from phrase_compare import export
from rack_compare import compare, measure, np, rate, root, wavfile

bundle = Path(sys.argv[1]).resolve()
folder = Path(sys.argv[2]) if len(sys.argv) > 2 else bundle.parent / "Factory sounds"
dest = root / "bias"
dest.mkdir(exist_ok=True)
preset = folder / "Asymmetric 808.vstpreset"
midi = preset.with_suffix(".mid")
events = []
t = 0.
for msg in mido.MidiFile(midi):
    t += msg.time
    if t >= 7.5:
        break
    if t >= 3.75 and not msg.is_meta:
        events.append((bytes(msg.bytes()), t - 3.75 + .5))
assert events and events[0][1]==.5

def render(enabled):
    p=load_plugin(str(bundle))
    p.load_preset(str(preset))
    assert p.mixer_curve=="Asymmetric" and not p.mixer_dc_coupling
    p.attenuator_1_input="DC"
    p.attenuator_1_amount=.25
    p.attenuator_1_audio_out="Noise"
    p.noise=1.
    p.mixer_dc_coupling=enabled
    q=load_plugin(str(bundle))
    q.raw_state=p.raw_state
    assert q.mixer_dc_coupling==enabled and q.attenuator_1_audio_out=="Noise"
    a,b=[s(events,duration=4.25,sample_rate=rate,buffer_size=block) for s,block in ((p,127),(q,512))]
    assert np.array_equal(a,b) and np.isfinite(a).all() and .001<np.max(abs(a))<1.
    x=a[:,rate//2:].T.astype(float)
    x[:96]*=np.linspace(0,1,96)[:,None]
    x[-960:]*=np.linspace(1,0,960)[:,None]
    print("DC mix",enabled,"state and 127/512 replay PASS")
    return x

parts=[render(x) for x in (False,True)]
with ZipFile(root/"Bentriarch-Bias.zip","w",ZIP_DEFLATED) as z:
    for asset in (preset,midi):
        z.write(asset,asset.name)
    for tag,mix in (("Bass",compare),("Beat",mix_bass)):
        name="Bias-"+tag
        export(dest,name,("AC "+tag,"DC "+tag),*mix(parts))
        audio=root/(name+".wav")
        page=root/(name+"-ABX.html")
        sr,pcm=wavfile.read(audio)
        assert sr==rate and pcm.shape==(360000,2)
        pair=np.split(pcm.astype(float)/32767,2)
        assert player([pair])[0]==page.read_text()
        levels=[measure(x) for x in pair]
        assert abs(levels[0][0]-levels[1][0])<.1 and max(m[1] for m in levels)<-1
        print(tag,"blind file and matched PCM16 PASS",levels)
        for asset in (audio,page):
            z.write(asset,asset.name)
    z.writestr("Play.txt","""Bias | Bentriarch 0.45 | 128 BPM
Load Asymmetric 808 on a fresh instance. In CV, set Attenuator 1 input to
DC, Amount to +25% and Audio Out to Noise. Set the Noise level to full.
The patch replaces the noise generator with a constant signal. Play the
third and fourth bars of the MIDI file after half a second of pre-roll. The first
pass uses DC mix off. Switch it on for the second pass at 3.75 seconds.
This moves the 808 to a different part of the asymmetric mixer curve.
Both passes use the stereo master. Raw mixer taps can carry DC and should
be recorded for analysis only. These are software comparisons.
""")
