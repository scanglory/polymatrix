# Bentriarch 0.59 · Playing defaults

Use a fresh instrument. Each VST3 preset loads a complete patch, including its sequence bank. Loading another sound can change these settings.

Playing defaults.vstpreset starts from Bentriarch's initial saw. It adapts nine settings from the Matriarch manual, pages 62–70. Turn Glide up to hear it. The starting sound keeps Glide at zero.

- Glide uses a fixed rate per octave and stops advancing when the gate closes.
- The oscillator tuning knobs span seven semitones each way.
- Delay uses Bright. When synced, time CV selects clock divisions.
- The external clock input expects four pulses per quarter note. The clock stays internal until patched.
- Keyed sequences transpose from the first recorded note. Arpeggios and keyed sequences wait for a grid boundary.
- Incoming velocity uses the Base curve.

External MIDI sends and MIDI clock following stay off. The input listens on all channels. Base response, delay brightness and glide scaling are software approximations. Both sides use Bentriarch. Hardware calibration is still pending.

## Strata

Play Strata.mid at 128 BPM through Strata Time and then Strata Rate. Both use the After Hours 808 and 240 ms legato glide. Rate applies the nine settings above. Listen for the first three-semitone slide about half a second into each pass. Fixed time takes 240 ms. Fixed rate takes about 60 ms. Octave slides have the same nominal duration.

In each comparison WAV the second pass starts at 3.75 seconds. The beat adds drums, bells and chords. The HTML files are offline blind tests of the two software performances.


## Verification

The [Matriarch manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf#page=62) describes global settings on pages 62–70. Bentriarch saves these choices per patch. Clock input mode and pulse resolution share one control.

[Recorded checks](../evidence/playing-defaults.txt) cover the nine changes across 342 host parameters, replay at 127 and 512 samples per block, and playback at 44.1, 48 and 96 kHz. At four pulses per quarter, routed 8 Hz and 10 Hz square waves produced quarter notes every 500 and 400 ms respectively. The isolated bass and full beat each matched within 0.01 LUFS between passes.
