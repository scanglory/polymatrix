"""Generate reproducible hardware comparison stimuli. No hardware audio is bundled."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import struct
from a3_midi import stimulus
from mixer_stacks import STACKS
from voice_probe import PROFILES, midi_notes

folder = Path("build/Reference")
folder.mkdir(exist_ok=True)


(folder/"three-A3.mid").write_bytes(stimulus())


def vlq(value):
    data = [value & 127]
    while value > 127:
        value >>= 7
        data.insert(0, 128 | (value & 127))
    return bytes(data)


def clip(name, notes, controls=()):
    events = list(controls)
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
clip("Chord-release", [(key, (1+5*bar)*960+i*240, (3+5*bar)*960 -
                        (480 if bar==1 and i==4 else 0) -
                        ((5-i)*96 if bar==2 else 0))
                       for bar in range(3) for i,key in enumerate((48,55,60,64,72))],
     [(11568,176,64,127),(12480,176,64,0)])
(folder/"Chord release.txt").write_text("""Chord release | 120 BPM | 4 solo passes
Play Chord-release.mid without quantization. Preserve leading silence and record
at least 14 seconds. Use a fixed gain. Save 48 or 96 kHz WAV files named
Lift-1.wav through Lift-4.wav, one oscillator audible at a time via the mixer.
Use triangle waves, all 8 ft, tuned to A440, detune and glide zero. Use low
mixer levels, filters open, no modulation, effects or patch cables. Set fast
attack, full sustain and about 1 s of amplifier release.
Select Four notes, Round-Robin On with Reset, Unison Off, Restore Stolen
Voices On. Log firmware, MIDI interface and settings. The last phrase uses
sustain CC64. Log whether your MIDI path handles it. Do not edit release
timing. MIDI events at a shared timestamp may be serialized in transit.
The first chord lifts together at 3 s. The second drops the fifth note
early at 7.5 s before the other keys lift at 8 s. The final chord lifts
under sustain and releases on pedal up at 13 s.
""")
clip("Glide", [(60,960,2016),(72,1920,3936),(60,3840,5856),
               (66,5760,7776),(60,7680,9600)])
clip("Rotation", [(48,960,1920),(55,1440,2880),(63,2400,3360),(70,3840,4320)])
for mode in ("Duo","Four","Rotation"):
    clip("Probe-"+mode, midi_notes(mode))
clip("Mixer-Taps", [(57,960,4800)])
clip("Mixer", [(57,960+2880*i,2400+2880*i) for i in range(3)])
(folder/"Read me.txt").write_text("""Bentriarch comparison clips | 120 BPM | no quantization or effects
Keep leading and trailing silence. Capture stereo line outputs with a fixed gain and no normalization.
Use 48 or 96 kHz WAV. Record device, firmware, settings and a panel photo with each take.

Start with Probe-Four.mid and Probe-Duo.mid for the single-take voice assignment test. Follow Voice probe.txt and Voice checklist.csv. These require different oscillator ranges from the optional solo recordings below.

three-A3.mid is a separate dry oscillator test. Record each waveform separately at the main stereo line outputs, PCM24. Use one oscillator at 8 ft, all others down, one fixed gain, stereo LP filters fully open, minimum resonance, zero tracking, centered spacing and envelope depth. Set minimum attack and release, full sustain, no modulation, delay, effects or processing. Note all levels, waveform, firmware, settings and instrument warm-up. The three one-second gates start at 1, 4 and 7 seconds. Export the whole 10 seconds. Leave 12 dB of recording headroom. Keep three separate passes for repeatability. Label them A, B and C in recording order. Keep gain and all settings fixed. Use A to set pitch and B to check repeatability. Reserve C for a blind comparison. Save each pass as an untrimmed ten-second stereo PCM24 file, for example Saw-A.wav, Saw-B.wav and Saw-C.wav.

Duo and Four: use the matching voice mode, low resonance, open filters, no delay, no glide, no modulation, sustain up. Make each oscillator distinguishable by choosing triangle, saw, square and narrow pulse in order, at 8 ft. Use round-robin reset and disable paraphonic unison. Record with stolen-note restoration off, then on. The last isolated note checks rotation reset.

Pairs uses staggered entries to identify the assignment of each oscillator. Enable four voices and paraphonic unison. Keep the same oscillator waveforms as Four. Capture all four combinations of Update Unison on Note-Off and Restore Stolen Voices. The first two held keys start at 1 and 1.5 seconds. At 2 seconds check which oscillator keeps the second pitch after adding the third key. The fifth note enters at 3 seconds. An inner key releases at 4 seconds. The second phrase isolates a two-to-one note release. Repeat with two voices.

Optional analyzer takes are separate from the stereo passes. Use 8 ft triangles in tune with high sustain and short release. Record one mono output with only one mixer channel up per take. Keep the leading silence. Name each file CASE-N.wav with N from 1 to 4 for the oscillator number. Cases are Duo, DuoRecall, Four, FourRecall, Pairs1 (neither option), Pairs2 (update only), Pairs3 (restore only), Pairs4 (both). Use Four mode for all Pairs takes. Keep round-robin reset on. Align each pass to the MIDI timeline.

Additional solo tests use the same triangle setup. For DuoPairs1 through DuoPairs4 use Duo.mid in two-note mode with paraphonic unison on. Use the same four combinations as Pairs1 through Pairs4 respectively. For Reset, Rotate and FirstFree use Rotation.mid in four-note mode with paraphonic unison and restoration off. Select Round-Robin Mode On with Reset, On, and Off respectively. Start the Rotate take with oscillator 1 next. If needed, record the initial oscillator number so a cyclic offset can be distinguished from a different rotation rule. The third key tests reuse of a free slot and the fourth tests a new phrase.

Glide.mid: for glide_capture.py, use a single mono line output. Select Mono, Last note, 8 ft triangle oscillator 1 only, open filter, high sustain, single trigger, legato glide, no modulation, delay or effects. Set Glide for roughly a half second on a one-octave transition. Keep this knob setting and record separately in LCT, LCR and EXP. Preserve the 1 second lead and export all 11 seconds. The jumps at 2, 4, 6 and 8 s are +12, -12, +6 and -6 semitones. Document the physical knob setting and record at least two independent passes.

Mixer-Taps.mid is a separate test for the oscillator and mixer jacks. Follow Mixer taps.txt and the recording checklist. Use Mixer.mid below only for the stereo line outputs.

Mixer: mono, triangle oscillator 1 at 8 ft, other mixer inputs down, open filters, low resonance, no tracking or effects. Capture one pass per mixer level at 9, 11, 1, 3 and 5 o'clock. Repeat with a second triangle at 8 ft tuned up seven semitones and matched mixer level. Name mono-oscillator stereo recordings Mixer-1-09.wav, Mixer-1-11.wav, Mixer-1-13.wav, Mixer-1-15.wav and Mixer-1-17.wav respectively. For two oscillators use Mixer-2-09.wav through Mixer-2-17.wav. Keep both stereo channels. Preserve absolute gain. Compare relative RMS gain, harmonics and intermodulation across levels before fitting the transfer function.
""")
(folder/"Mixer taps.txt").write_text("""Bentriarch | Mixer measurement session

Use Mixer-Taps.mid for each take. It plays MIDI 57 from 1 to 5 seconds at 120 BPM with silence on both sides. Record one file per row in Mixer checklist.csv. Keep the entire six seconds. Use WAV at 48 or 96 kHz, preferably 24-bit PCM. Keep the rate, simultaneous channel timing and matched input gains fixed throughout. Monitor the loudest combination before recording and leave headroom. Disable processing, normalization and automatic gain. Save the firmware version, warm-up time, levels, interface settings, coupling and photos of knob positions with the session.

Use Mono, no glide, no pitch modulation, oscillator sync off, noise off and all unused mixer inputs down. Set both oscillators to triangle and 8 ft. Tune oscillator 1 to 220 Hz. Tune oscillator 2 to about 337 Hz (approximately 738 cents up) for the two-oscillator takes. This interval is specific to this test. Clock positions 13, 14, 15, 16 and 17 mean 1, 2, 3, 4 and 5 o'clock.

Fit, Check and Between use two simultaneous channels. Put oscillator 1 Wave Out on the left and Mixer Out on the right. Turn mixer channel 2 all the way down. Fit supplies the five settings used to estimate the transfer. Re-record them separately for Check. Between tests the four remaining knob positions. Do not reuse a recording.

Pair and Cross use three simultaneous channels in order. Record oscillator 1 Wave Out, oscillator 2 Wave Out, then Mixer Out together as one three-channel WAV. Pair uses equal knob settings. Cross reverses the order on channel 2. The mark in the filename always specifies channel 1. Keep the oscillator and mixer outputs on the same calibrated scale as before.

Optional extension for four or five simultaneous inputs. Follow Mixer stacks.csv in addition to Mixer checklist.csv. Use Mixer-Taps.mid again, the same interface gains and 8 ft triangles at 220, 337, 271 and 407 Hz in oscillator order. Set a wide enough tuning span for the intervals (+738, +361 and +1065 cents). Keep the unused fourth mixer input down for Trio. Record each wave output in order followed by Mixer Out, in one interleaved multichannel WAV. Reserve these takes for testing only.

Optional stereo listening comparison. Record separate Mixer.mid performances with the same three or four triangle pitches, all active mixer levels at 3 o'clock and unused channels down. Follow the open-filter main output instructions. Call these Mixer-3-15.wav and Mixer-4-15.wav. These use the two main outputs, not the tap channels.

The analyzer uses the center second. Keep raw recordings. Do not apply software delay compensation to hardware recordings. A two-input setup can capture Fit and Check for partial analysis, but cannot establish the simultaneous two-oscillator result. Stereo main outputs and modular mixer taps are different tests.
""")
rows = ["file,osc_1_clock,osc_2_clock,channels,recorded,notes"]
marks = ["09","11","13","15","17"]
for group in ("Fit","Check","Between","Pair","Cross"):
    for i,a in enumerate(["10","12","14","16"] if group=="Between" else marks):
        b = a if group=="Pair" else marks[-1-i] if group=="Cross" else "off"
        rows.append(f"{group}-{a}.wav,{a},{b},{2 if b=='off' else 3},,")
(folder/"Mixer checklist.csv").write_text("\n".join(rows)+"\n")
rows = ["file,osc_1_clock,osc_2_clock,osc_3_clock,osc_4_clock,channels,recorded,notes"]
for name,positions in STACKS.items():
    levels = [str(x) for x in positions] + ["off"]*(4-len(positions))
    rows.append(",".join([name+".wav",*levels,str(len(positions)+1),"",""]))
(folder/"Mixer stacks.csv").write_text("\n".join(rows)+"\n")
(folder/"Voice probe.txt").write_text("""Bentriarch | One-take oscillator assignment probe

One mono recording per setting. Start with Four mode, Round-Robin On with Reset, Paraphonic Unison off and Restore Stolen Voices off. For a second pass change only Restore to on. If time permits, repeat in Duo mode and work through the checklist. Record independent repeats when possible.

Play the matching Probe-Four.mid (17.5 seconds) or Probe-Duo.mid (12.5 seconds) from the start at 120 BPM. Keep the entire clip with the first and last second of silence. Do not transpose or quantize. Record a single main line output to mono WAV at 48 or 96 kHz, preferably 24-bit PCM. Use the same gain for every pass. Leave at least 12 dB of peak headroom. Keep a copy of the raw recording.

Select triangles on all oscillators. Set OSC 1 to 16 ft, OSC 2 to 8 ft, OSC 3 to 4 ft and OSC 4 to 2 ft. Tune to A440, no detune, no sync, modulation, patch cables, delay, glide or effects. Choose stereo low pass with both filters fully open, spacing centered, resonance and tracking down, no envelope depth. Set minimum attack, full sustain and short release near 20 ms. Keep noise down and use equal, low mixer levels to limit distortion. The default MIDI 65 should produce about 175 Hz on OSC 1 at 16 ft. Confirm tuning before recording.

For Probe-Four and Probe-Duo choose Round-Robin On with Reset. For the separate Probe-Rotation.mid test use four voices with unison off. Record the full 20.5 seconds. Try each Round-Robin option with Restore off and on. Keep the same tuning and level. No need to reset the starting oscillator for continuous rotation. Read the three switches from the checklist. Update is irrelevant with Unison off. Firmware, panel photos, warm-up time, instrument identifier and any deviations belong in the session log. Use anonymous filenames and keep the settings key separate until after analysis.

A complete take includes two steals in the last phrase. Preserve discrepancies. The analyzer reports stable notes and cannot certify how quickly a voice responds. If it cannot resolve a take, keep that recording and use the separate solo tests to investigate.
""")
rows = ["file,mode,unison,update,restore,firmware,notes,probe,round_robin"]
for mode in ("Four","Duo"):
    for i,name in enumerate(PROFILES):
        rows.append(",".join(["",mode,"on" if i>=2 else "off",
                              "n/a" if i<2 else "on" if i in (3,5) else "off",
                              "on" if i in (1,4,5) else "off","","",mode,"On with Reset"]))
for rr in ("On with Reset","On","Off"):
    for restore in ("off","on"):
        rows.append(f",Four,off,n/a,{restore},,,Rotation,{rr}")
(folder/"Voice checklist.csv").write_text("\n".join(rows)+"\n")
(folder/"Delay test.txt").write_text("""Stereo delay reference | three-A3.mid | 120 BPM
Capture two stereo main-output passes at 48 or 96 kHz PCM24, 10 seconds
from the MIDI start. Use one 8-foot saw oscillator at A3, mono mode,
minimum attack and release, full sustain, stereo low pass fully open,
zero spacing, resonance, envelope amount, detune and modulation.
Set the delay to 375 ms (dotted eighth at 120 BPM), Bright, centered
spacing, zero feedback and ping pong off. Disable other processing.
Record Delay-dry.wav with Mix fully down, then Delay-wet.wav fully up.
Use fixed gain with ample headroom. Keep both channels and all silence.
Document mixer level, firmware and clock source. Keep repetitions and
reserve an independent pair for listening after calibration.
""")
with ZipFile("build/Bentriarch-Reference.zip","w",ZIP_DEFLATED) as z:
    for name in ("Delay test.txt","Chord-release.mid","Chord release.txt","Voice probe.txt","Voice checklist.csv","Probe-Duo.mid","Probe-Four.mid","Probe-Rotation.mid","three-A3.mid","Duo.mid","Four.mid","Pairs.mid","Rotation.mid","Glide.mid","Mixer.mid","Mixer-Taps.mid",
                 "Mixer taps.txt","Mixer checklist.csv","Mixer stacks.csv","Read me.txt"):
        z.write(folder/name,name)
