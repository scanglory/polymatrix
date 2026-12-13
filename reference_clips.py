"""Generate reproducible hardware comparison stimuli. No hardware audio is bundled."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import struct
from a3_midi import stimulus

folder = Path("build/Reference")
folder.mkdir(exist_ok=True)


(folder/"three-A3.mid").write_bytes(stimulus())


def vlq(value):
    data = [value & 127]
    while value > 127:
        value >>= 7
        data.insert(0, 128 | (value & 127))
    return bytes(data)


def clip(name, notes):
    events = []
    for pitch, start, end in notes:
        events.extend([(start, 144, pitch, 96), (end, 128, pitch, 0)])
    cursor = 0
    track = bytes.fromhex("00 ff 51 03 07 a1 20")
    for tick, status, key, value in sorted(events):
        track += vlq(tick - cursor) + bytes((status, key, value))
        cursor = tick
    track += vlq(960) + bytes.fromhex("ff 2f 00")
    header = struct.pack(">4sIHHH4sI", b"MThd", 6, 0, 1, 480, b"MTrk", len(track))
    (folder / (name + ".mid")).write_bytes(header + track)


clip("Duo", [(48,960,4800),(55,1440,4320),(63,1920,3360),(60,5760,6720)])
clip("Four", [(48,960,5760),(55,1440,3840),(63,1920,5280),(70,2400,4800),
              (77,2880,4320),(60,6720,7680)])
clip("Pairs", [(48,960,6240),(55,1440,3840),(60,1920,5280),(64,2400,4800),
               (72,2880,4320),(48,7200,8640),(55,7680,9600)])
clip("Glide", [(60,960,2016),(72,1920,3936),(60,3840,5856),
               (66,5760,7776),(60,7680,9600)])
clip("Rotation", [(48,960,1920),(55,1440,2880),(63,2400,3360),(70,3840,4320)])
clip("Mixer", [(57,960+2880*i,2400+2880*i) for i in range(3)])
(folder/"Read me.txt").write_text("""Bentriarch comparison clips | 120 BPM | no quantization or effects
Keep leading and trailing silence. Capture stereo line outputs with a fixed gain and no normalization.
Use 48 or 96 kHz WAV. Record device, firmware, settings and a panel photo with each take.

three-A3.mid is a separate dry oscillator test. Record each waveform separately at the main stereo line outputs, PCM24. Use one oscillator at 8 ft, all others down, one fixed gain, stereo LP filters fully open, minimum resonance, zero tracking, centered spacing and envelope depth. Set minimum attack and release, full sustain, no modulation, delay, effects or processing. Note all levels, waveform, firmware, settings and instrument warm-up. The three one-second gates start at 1, 4 and 7 seconds. Export the whole 10 seconds. Leave 12 dB of recording headroom. Keep three separate passes for repeatability.

Duo and Four: use the matching voice mode, low resonance, open filters, no delay, no glide, no modulation, sustain up. Make each oscillator distinguishable by choosing triangle, saw, square and narrow pulse in order, at 8 ft. Use round-robin reset and disable paraphonic unison. Record with stolen-note restoration off, then on. The last isolated note checks rotation reset.

Pairs uses staggered entries to identify the assignment of each oscillator. Enable four voices and paraphonic unison. Keep the same oscillator waveforms as Four. Capture all four combinations of Update Unison on Note-Off and Restore Stolen Voices. The first two held keys start at 1 and 1.5 seconds. At 2 seconds check which oscillator keeps the second pitch after adding the third key. The fifth note enters at 3 seconds. An inner key releases at 4 seconds. The second phrase isolates a two-to-one note release. Repeat with two voices.

Optional analyzer takes are separate from the stereo passes. Use 8 ft triangles in tune with high sustain and short release. Record one mono output with only one mixer channel up per take. Keep the leading silence. Name each file CASE-N.wav with N from 1 to 4 for the oscillator number. Cases are Duo, DuoRecall, Four, FourRecall, Pairs1 (neither option), Pairs2 (update only), Pairs3 (restore only), Pairs4 (both). Use Four mode for all Pairs takes. Keep round-robin reset on. Align each pass to the MIDI timeline.

Additional solo tests use the same triangle setup. For DuoPairs1 through DuoPairs4 use Duo.mid in two-note mode with paraphonic unison on. Use the same four combinations as Pairs1 through Pairs4 respectively. For Reset, Rotate and FirstFree use Rotation.mid in four-note mode with paraphonic unison and restoration off. Select Round-Robin Mode On with Reset, On, and Off respectively. Start the Rotate take with oscillator 1 next. If needed, record the initial oscillator number so a cyclic offset can be distinguished from a different rotation rule. The third key tests reuse of a free slot and the fourth tests a new phrase.

Glide.mid: for glide_capture.py, use a single mono line output. Select Mono, Last note, 8 ft triangle oscillator 1 only, open filter, high sustain, single trigger, legato glide, no modulation, delay or effects. Set Glide for roughly a half second on a one-octave transition. Keep this knob setting and record separately in LCT, LCR and EXP. Preserve the 1 second lead and export all 11 seconds. The jumps at 2, 4, 6 and 8 s are +12, -12, +6 and -6 semitones. Document the physical knob setting and record at least two independent passes.

Mixer: mono, triangle oscillator 1 at 8 ft, other mixer inputs down, open filters, low resonance, no tracking or effects. Capture one pass per mixer level at 9, 11, 1, 3 and 5 o'clock. Repeat with a second triangle at 8 ft tuned up seven semitones and matched mixer level. Name mono-oscillator stereo recordings Mixer-1-09.wav, Mixer-1-11.wav, Mixer-1-13.wav, Mixer-1-15.wav and Mixer-1-17.wav respectively. For two oscillators use Mixer-2-09.wav through Mixer-2-17.wav. Keep both stereo channels. Preserve absolute gain. Compare relative RMS gain, harmonics and intermodulation across levels before fitting the transfer function.
""")
with ZipFile("build/Bentriarch-Reference.zip","w",ZIP_DEFLATED) as z:
    for name in ("three-A3.mid","Duo.mid","Four.mid","Pairs.mid","Rotation.mid","Glide.mid","Mixer.mid","Read me.txt"):
        z.write(folder/name,name)
