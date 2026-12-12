# Matriarch functionality audit · Bentriarch VST3 0.13.0

**99% goal unmet.** The [task inventory](matriarch-controls.csv) has 38 available, 11 partial and 19 missing tasks. Strict coverage is 38/68 (55.9%). Even granting every partial task full credit gives 49/68 (72.1%). These figures describe this checklist only. Each row has equal weight. For example, four independent level controls count as one task, as does recording a polyphonic sequence.

I used the [January 2023 Moog manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) with the [verified reference hash](REFERENCE.md), and inspected the VST3 parameters, editor, MIDI path and DSP. Page numbers refer to printed pages. Available means a player can perform the stated task. Partial means limited range, coupled controls, a workaround, or unresolved behavior. Missing includes engine-only controls, even when the command-line instrument supports them. FL Studio features earn no credit. This first inventory groups related actions and excludes physical connectors as hardware, servicing and global setup. It does not certify the complete instrument or measure how closely it sounds like a Matriarch.

## What changed in 0.13

Sound has a master sync gate and three independent follower links. The ordinary tuning range remains in effect during sync. Hardware-specific tuning expansion and spectral matching are still open. [Trap test](../evidence/trap.txt) covers a mono bass slide, buffer sizes, pitch and release. The sync comparison uses the same MIDI with a detuned second oscillator.

## What changed in 0.12

Sixteen more tasks are accessible in Flow. This counts host tempo divisions for the clock task. Clock inputs via physical patch cables, tap tempo and independent left-channel clock divisions are outside that row. The main cutoff range and self-oscillation remain open. The current feedback coefficient stays below the theoretical oscillation threshold.

## What the tests prove

- [Packaged VST3](../evidence/package-check.txt) passed discovery, audio recall and buffer sweeps at 44.1, 48 and 96 kHz. At 48 kHz, changing each of 26 Sound controls individually changed the render. That checks responsiveness. It does not verify the hardware range, taper or timbre.
- [Shared patch panel](../evidence/play.txt) passed cable editing in the standalone. The native editor test checks 72 empty routes. The host test checks one signed route and sample-identical recall. A six-by-twelve control matrix cannot substitute for the instrument's 90 inputs, outputs and mult points.
- [Migration tests](../evidence/plugin.txt) restored an edited 0.11 VST3 state into 0.13 after setting Drone. The audio matched sample for sample at all three test rates. This was a JUCE host test using the old binary. No FLP was opened.
- FL Studio on the target Mac, a physical MIDI controller and controlled hardware audio comparison remain untested.

## How to close and verify the gap

1. Complete cutoff range, resonance behavior and timing controls. Compare sweeps and impulse responses with hardware.
2. Add linear FM, both modulation generators and keyboard expression. Verify frequency, timing, source polarity and channel assignment.
3. Map each of the 90 patch points to its direction, signal type, normal connection, override behavior and usable range. Test representative manual patches including audio-rate connections and mults. Count unique functional endpoints separately from possible routes.
4. Add clocking, arpeggiator, sequence recording, storage and performance editing. Check step timing across tempo changes and host resets.
5. Before claiming 99%, expand and freeze the task list against every manual section, including global settings and patch-point tests. Require at least 99% passing with no credit for partial or untested tasks. With only 68 rows, even one miss falls below 99%. Keep FL Studio acceptance and [matched hardware listening tests](REFERENCE.md) separate.
