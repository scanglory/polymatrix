# Voice allocation and sequencer timing

The audit used the [Matriarch manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) in `build/manual.txt`, printed pages 47–48, 50–51 and 68–69, plus global setting 0.1. Results describe software behavior. A comparison with a physical Matriarch still requires [controlled recordings](VOICE-PROBE.md).

## Reproduced defects

| Test | Before | After |
|---|---|---|
| Tie MIDI 48 and 60 into 48 and 62 in Duo with Reset | 62 stole 48, then 60 lifted. The second oscillator pair fell silent. | 48 holds through the tie. The engine and MIDI output release 60 before starting 62 on the same sample. Ties with no common pitch still overlap for glide. |
| Record MIDI 48 through 52 as a chord in Duo, with velocities 49 through 53 | The step stored 48 through 51 at velocity 52. | The step stores 48 and 49 at velocity 50. The manual sets a limit per voice mode. Retaining the first distinct pitches up to that limit follows Bentriarch's existing four-note convention. This affects new recordings only. |
| Run four ratchets per 100 ms step with a 50% gate at 48 kHz | The second release landed on sample 1801 and the third attack on 2401. | They land on 1800 and 2400. The subdivision check uses the same floating-point tolerance as the step clock. |

## Checks

[The regression test](../dsp_audit_test.cpp) passed all 66 single-pitch substitutions across full Duo and Four chords and 11 allocation policies. The timing test compared each sample against an integer reference across 72 combinations of 44.1, 48 and 96 kHz, internal, grid and one-pulse-per-step clocks, and one through eight ratchets. It checks four straight steps per case.

The existing tests also passed for mono priority, glide, multi-trigger envelopes, oscillator rotation, stolen-note recall, live allocation changes, 9,944 simultaneous release permutations, independent key ownership and clock division. The separate 16-bar PPQN test measured a maximum error of 1.5 samples at 44.1 kHz and one sample at 48 and 96 kHz under its 128 BPM triplet pattern.

Run from the project root with Clang and C++20.

```sh
set -e
for name in dsp_audit tie sequence_modes independent unison pulse_clock live_assignment chord_release glide articulation performance
do
  clang++ -std=c++20 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
    "${name}_test.cpp" -o "/tmp/audit-${name}"
  "/tmp/audit-${name}"
done
```

The optional MIDI check passed with the JUCE output buffer on macOS. It verifies that both events share a sample position and the common pitch receives no release or retrigger. A host may reorder events during transport. This command uses the existing Release shared library.

```sh
clang++ -std=c++20 -O1 -DTEST_MIDI_OUTPUT -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_USE_CURL=0 -DJUCE_WEB_BROWSER=0 -DNDEBUG -Ivendor/JUCE/modules \
  dsp_audit_test.cpp build/BentriarchSynth_artefacts/Release/libBentriarch_SharedCode.a \
  -framework Foundation -framework Cocoa -framework CoreAudio -framework AudioToolbox \
  -framework CoreMIDI -framework IOKit -framework Security -framework Accelerate \
  -o /tmp/audit-midi && /tmp/audit-midi
```
