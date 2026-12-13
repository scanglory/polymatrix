# Bentriarch vs Matriarch · 0.77.0 · Pre-beta

**Provisional software coverage is 68/68.** Overall equivalence is unmeasured. Beta requires 99% functional coverage. The original 68-task inventory is too broad to establish that on its own. An available task means that a playing action is possible. It does not certify matching range, defaults, patch behavior or sound.

| Scope | Findings | Limits |
|---|---|---|
| [Playing tasks](matriarch-controls.csv) | 66 available plus two provisional passes | 66/68 (97.1%) before assumptions. A single row covers all four oscillator levels. For example pitch bend counted before its range was adjustable. |
| [Global settings](matriarch-globals.csv) | 41 available, 14 specific to hardware | Manual pp. 62–70. Each software setting has a counterpart. Defaults, routing and timing can differ. Some overlap with playing tasks. |
| [Patch points](matriarch-jacks.csv) | 49 inputs, 33 outputs and eight mult sockets inventoried | Two four-socket mults combine and distribute the six utility rows. Physical voltage ranges are outside the plugin. |
| Layout | Ten modules in Matriarch order, dual sustain faders, 49 keys, performance controls, 18 local sockets and ten detail pages | Additional routes use menus. The hardware has 90 patch points. Light placement and timing are approximations. |
| Sound | Software controls and [three-pass blind tests](TESTING.md#repeat-listening-test) | No matched physical reference. No sonic percentage. |
| Host | [Mac validation](../evidence/mixer-morph.txt) and [native checks](../evidence/package-check.txt) | FL Studio and Juno have not been tested together. |

Run python3 audit_inventory.py to verify row counts and identifiers. Classifications are a manual review. Avoid adding overlapping tables together. For a broader percentage, map each distinct behavior once and verify range, default, disconnect and recall cases. Keep sound and usability evidence separate.

[Playing defaults](PLAYING-DEFAULTS.md) provides an optional VST3 starting sound for the nine differences in glide, tuning, delay, clock input, keyed timing, transposition and velocity. It leaves the factory initialization and MIDI sends unchanged. [Playback checks](../evidence/playing-defaults.txt) test the software behavior. Physical control response and the 68-task inventory remain separate.

[Trill](TRILL.md) tests the held-chord example from manual section 4.5. The [VST3 measurements](../evidence/trill.txt) track MIDI 54, 57 and 61 relative to their initial levels at six points in the phrase. After two voices are stolen and the upper notes lift, Reset retains only 61. Reset + recall restores all three. Hardware comparison remains open.

## Provisional software passes

Both rows remain Partial in the evidence column. The separate credit field allows a planning count of 68/68. This count covers playing tasks only. It cannot establish a percentage match in sound or a completed beta.

- **Voice allocation.** Assume stealing the oldest sounding key and optionally restoring the newest displaced key still held is a useful implementation of the playing task. In the [0.76 trill test](../evidence/trill.txt), Reset retained one of the original three notes after two steals and Reset + recall restored all three at 44.1, 48 and 96 kHz. Compare isolated oscillator assignment on the hardware using the same note order. Reopen the assumption if the stolen or restored keys differ.
- **Mixer saturation.** Assume the adjustable asymmetric curve, level taper and summed drive provide the required clean-to-driven range. [48 software captures](../evidence/stages-taper.txt) check the taper and combined inputs against software predictions. Compare direct wave and mixer taps across the same knob positions on a physical unit. Reopen the assumption if the controls cannot reproduce the measured gain or compression.

## Findings and fixes

- **Direct front-panel controls, 0.77.** Eight range and waveform dials and four three-position banks replace twelve dropdowns. [Panel review](TESTING.md#panel-control-review) covers keyboard operation and linked parameters. This changes access to existing functions. It does not add tasks to the inventory.

- **Filter saturation, 0.76.** Optional [interstage saturation](MIXER.md#interstage-saturation) changes the transfer between ladder stages in both filters. The front panel retains the ten-section order and 18 visible patch sockets. The detail pages and additional toolbar controls differ from the hardware.

- **Sustain reset, 0.75.** [Pedal handoffs](TESTING.md#pedal-handoffs) cover 96 overlapping-chord transitions. A MIDI reset now releases the addressed pedal without dropping held keys. The physical Matriarch's oscillator selection under steals remains unverified.

- **Shared timing, 0.74.** Either mult can send the same pulse to LFO sync, arp clock, reset, run or delay sync. [Software checks](TESTING.md#shared-timing) cover the added paths. These extend existing tasks and leave the 66/68 count unchanged.

- **Shared envelope gates, 0.72.** Either mult can feed the filter trigger, amp trigger or both. The [tests](../evidence/mult-gates.txt) check source summing, gate thresholds, self-triggering, silent connections and removal. The digital threshold and attack latch are software choices. Hardware voltage and timing equivalence remain unmeasured.

- **Mixer aliasing, 0.69.** Optional [HQ drive](MIXER.md#hq-drive) reduces measured off-grid energy on driven chords. Matching the Matriarch saturation curve remains open.

- **MIDI voice changes, 0.68.** The VST3 can now receive 16 panel switches including Voice Mode and Multi Trig ([manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) pp. 51 and 74–75). [Turnaround](TESTING.md#voice-mode-switches) verifies the return of a held chord after changing capacity in Reset + recall. The software rebuilds the slots from held keys when capacity changes. Physical oscillator order during that transition still needs a matching capture. MIDI switch timing depends on the host.
- **Oscillator mult destinations, 0.67.** Both four-socket mults can route audio and control signals into the four linear FM and four PWM jacks ([manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) pp. 17, 40–44). Each unique utility row contributes once per jack, even when both mults send it. A driven mult replaces the previous source until disconnected. The software sums and limits the signals. Passive loading, voltage calibration and cable impedance remain unverified. [Tests](TESTING.md#oscillator-mult-destinations) cover summing, switching and recall. The existing inventory already counts these endpoints.
- **Front delay controls, 0.66.** The [manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) describes the Time, Spacing, Sync/Tap and Ping Pong controls on pp. 32–33. The panel now switches to note divisions, supports a separate tapped clock and shows both flash rates. A stored millisecond offset remains in use until Spacing moves. Turning Time on the panel carries the left division along until a limit is reached. Direct host automation keeps independent absolute choices. The six divisions and 800 ms hold are software choices. The front end uses existing delay circuits. This does not establish calibrated hardware timing, feedback or BBD tone.
- **Plug animation, 0.65.** The two patch views share eight withdrawal angles per colour. This visual change adds no routing destinations or functional coverage.
- **Staircase, 0.64.** The modulation triangle now samples on the step clock, including swing, keyed restart and external divisions. The rate indicator uses that same event. [Timing checks](TESTING.md#staircase-timing) measure software behavior. Waiting for the first external pulse at the bottom of the triangle and continuing an internal clock without notes are implementation choices awaiting hardware confirmation. Older Staircase patches can sound different.
- **Internal clock and utility connections, 0.63.** All six utility rows accept Clock Out and all six row outputs at both the signal and gain inputs. Clock Out follows its own PPQN and play settings. The separate Step clock follows the pattern. Links from a utility use its previous sample, bounded to ±1. This includes audio signals, so a long chain can alter phase or clip a summed source. [Ripple](TESTING.md#utility-links-and-ripple) exercises the new path. This expands routing within an existing playing task.
- **Panel and timing, 0.62.** Both ends of a matrix cable can move in Patch. The main panel shows arpeggiator, main and auxiliary LFO and delay activity. The delay indicator uses the base period, without audio-rate CV offsets. Fast rates display steadily. The [DSP audit](DSP-AUDIT.md) covers tied chords, recording limits and gate timing. These checks do not establish hardware equivalence.
- **Panels and cable movement, 0.61.** Graphite and colour-coded finishes use the same parameters. Existing modulation cables can move to a new destination in one drag. This affects the 6 by 12 Patch matrix. Other routing pages still use selectors. [Checks](../evidence/panel-motion.txt) cover the editor and software playback. The task count and physical sound comparison remain open.

- **Filter switching, 0.60.** Both VCF taps follow the six-millisecond fade. An explicit VCF 1 to VCF 2 cable keeps each topology's own signal during the transition. [Regression results](../evidence/filter-switch.txt) cover all six directions with both normal and explicit wiring in the engine. The VST3 check switches stereo to series with both VCAs patched. It measures the first sample against uninterrupted playback. This improves continuity without changing the task count.

- **Cutoff CV, manual p. 24.** Before 0.33 Cutoff 1 failed to drive an empty Cutoff 2. Link cutoff CV now defaults on for new sounds. A silent cable into Cutoff 2 interrupts the feed. Old projects keep independent inputs. [Host tests](../test_cutoff_link.py) cover both channels and state recall.
- **Modulation and performance, 0.34.** [Tests](../evidence/modulation-ranges.txt) exercise four changes. The auxiliary LFO can reach 620 Hz through CV (p. 43). The knob ends at 520 Hz. Pitch bend now spans 0–12 semitones, the main square supports both polarities, and the high pass can feed Noise Out and sample-and-hold. Noise filter calibration and exact internal pickup points need hardware measurements. These additions move three global rows to available. They change no playing task counts.
- **Sequencing, 0.35.** [Tests](TESTING.md#sequence-playback-options) cover Resume (2.6), Queue (2.9) and No repeats (4.7). These move three settings from partial to available. Clock, transpose, glide and tuning defaults differ.
- **MIDI and CV, 0.36.** [Tests](TESTING.md#keyboard-and-sequencer-outputs) cover MIDI channel selection (1.1), idle keyboard mirroring (5.1) and playback mirroring (5.2). Three more settings move from partial to available. New sounds start with separate keyboard and step sources. Earlier sessions keep voice-based keyboard sources. These changes add no new physical jacks.
- **Clock routing, 0.37.** [Tests](TESTING.md#master-clock-output-and-key-timing) cover playing or continuous pulses (2.2), immediate or grid-aligned key starts (2.7) and 14 output resolutions (3.2). The last output pair carries the master pulses. The original Step clock still follows steps. The host must support auxiliary outputs. These are software equivalents and do not establish electrical compatibility.
- **Note output, 0.38.** [VST3 tests](TESTING.md#midi-note-output) cover output channel (1.2), local pattern disconnect (1.8), pattern notes (2.3) and keyboard notes (4.10). Both sends start off to avoid unexpected loops.
- **Keyboard expression, 0.39.** [Host and audio tests](TESTING.md#keyboard-expression) cover the pitch and modulation wheel send (4.9) and four velocity choices (5.3). The curves are software approximations.
- **Program changes, 0.40.** [Host tests](TESTING.md#sequence-program-changes) cover choosing a saved sequence via program change (1.9) and sending a program change on selection (1.10). VST3 event support varies by host.
- **Tuning tables, 0.41.** [Tuning tests](TESTING.md#tuning-tables) cover scale selection (4.6), SysEx files, live retuning, RPN 3, project recall and glide. The instrument uses a shared tuning bank per instance. Hosts can filter live SysEx.
- **Panel MIDI, 0.42.** [Controller tests](TESTING.md#panel-controller-messages) cover panel transmission (4.8) and opt-in reception of the 11 continuous controls. Output also covers 22 switches and selectors. Enabling a route starts silently. The mapping follows the controller ranges on pp. 74–75. Clock Out is a separate audio pulse stream.
- **MIDI clock, 0.43.** [Mac port tests](TESTING.md#virtual-midi-clock) cover input (1.5) and output (1.6) at 24 PPQN with Start and Stop, clock only, or Off. Both default to Off, unlike the hardware. The Mac ports bypass the VST3 MIDI event path. Host scheduling and physical MIDI timing remain unverified in FL Studio.
- **Chord release, 0.44.** [Release tests](TESTING.md#chord-release) cover note-off ordering, two steals, recall, pedal-up and the distinction between simultaneous and staggered releases. The manual describes pre-mixer oscillator gates and a shared amplifier on p. 50. Keeping the last sounding chord intact on a simultaneous release is a software choice. No controlled hardware take resolves the assignment question yet.
- **Mixer DC coupling, 0.45.** The manual describes CV summing and oscillator input gates on p. 19. [DC mix](MIXER.md#using-a-control-voltage-at-the-mixer) preserves steady utility signals at the five mixer inputs. A separate check routes the raw mixer output back to pitch. The hardware connection is fixed. Bentriarch defaults to AC coupling for utility audio so older patches retain their sound. This extends existing patch tasks and leaves the saturation curve uncalibrated.
- **Oscillator patching, 0.46.** [Host tests](TESTING.md#oscillator-wave-outputs-and-utility-modulation) verify optional continuous Wave Out pairs, utility routing to all four linear FM and PWM inputs, and the first attenuator's normal connection. The manual describes these jacks on pp. 16–17 and pre-mixer gates on p. 50. Host buses use digital levels and require the DAW to keep processing. These routes extend existing tasks.
- **Filter self-oscillation, 0.47.** The previous task counted only low-pass oscillation. [Tests](TESTING.md#filter-self-oscillation) now cover the high pass in both parallel and series and both low passes in stereo. The boost threshold and startup time need physical measurements. This improves an existing task without changing the count.
- **Initial voice allocation, 0.48.** The initial VST3 patch now follows Round-Robin On with Reset (manual pp. 51 and 68). The 20 other factory sounds retain Stack all. [Isolated oscillator tests](TESTING.md#initial-voice-allocation) check which voices enter, release and stay silent. Repeating the active mode leaves the current assignment intact. The order of complex steals and exact drone startup still need hardware comparison.
- **Mixer taper, 0.49.** The manual describes gentle distortion above 11 o’clock on p. 18. [Adjustable taper](MIXER.md#adjust-the-level-taper) brings onset near 40% for one unit-peak input at unity Drive with a 1.12 exponent. The mapping assumes a 7 to 5 o’clock sweep. The calibration tests use software audio. The mixer remains partial.
- **Parallel sockets, 0.50.** The two [mults](TESTING.md#parallel-audio-and-cv-routing) implement one-to-three distribution and summing as described on manual pp. 40–44. Eight sockets can connect any of six utility outputs to 17 CV and 11 audio targets. Direct patching still works. No electrical loading or arbitrary socket-to-socket chains are modeled. These two playing tasks were already counted.
- **Delay timing, 0.51.** Flow accepts three taps independently of the arpeggiator. Long allows positive CV and slow host divisions to exceed 780 ms. The manual describes tap timing, longer patched times and synchronized CV on pp. 32–35. The three-second cap, tap tolerance and control scaling are software choices. [Timing checks](TESTING.md#independent-delay-tap) cover existing delay tasks. Physical delay coloration remains unverified.
- **Clocked delay, 0.52.** Two independent lines model the stereo architecture in the [Matriarch manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf#page=32). Variable clocking, filtering and companding draw on [Raffel and Smith](https://dafx10.iem.at/papers/RaffelSmith_DAFx10_P42.pdf). [Software tests](TESTING.md#clocked-stereo-delay) refine the existing delay tasks without changing the inventory.
- **Live allocation, 0.53.** After a fifth-note steal, turning recall on used to move the sounding pitches in paired mode. Changing allocation during release could also silence the tail. [Live changes](TESTING.md#live-voice-changes) preserve the current slots within each allocation family and keep the release intact. This is a software continuity choice. The hardware comparison remains open.
- **Mixer limits, 0.54.** The asymmetric mixer exposes both saturation limits and the knee. [Preset fitting](MIXER.md#fit-a-mixer-preset) checks 19 independent takes after rounding all four controls. The tests use Bentriarch as the source. Hardware calibration remains open.
- **Utility clocks, 0.55.** All six utility rows can drive LFO sync, Step clock, Step reset, Run gate and Delay sync. [Clock tests](TESTING.md#utility-clocks-and-gates) cover disconnect, simultaneous destinations, held reset, PPQN and state recall. These extend the paths to five existing inputs. The thresholds use normalized digital signals. A one-sample delay keeps feedback causal.
- **Deep Tone, 0.56.** [Optional A/B transitions](TESTING.md#deep-tone) can run two different filter configurations at once and blend their output. This production feature earns no additional Matriarch coverage.
- **Ties, 0.57, manual p. 48.** The earlier sequencer extended a step but released the gate between different pitches. [Recording and playback checks](TESTING.md#sequencer-ties) now cover overlapping mono input, tied copies and legato MIDI output. This improves an existing task. The inventory count stays the same.
- **Envelope triggers, 0.58, manual pp. 27–28.** Both envelope inputs accept three extra routing rows alongside the original three attenuators. [Tests](TESTING.md#envelope-trigger-routes) cover separate accents, silent patches, end pulses and keyboard restoration. The jack and task counts stay unchanged.
- **Mixer performance control, 0.59.** [Morph mixer](TESTING.md#morph-mixer) adds a continuous transition between two software mixer circuits or two sets of asymmetric controls. It adds no hardware coverage. Physical taper, saturation and headroom still need calibration.
- **DSP.** The plugin selects model 1 at 4× in Plugin.cpp. Filter.h solves resonance with saturation at the summing node. Interstage compression is an experimental alternative. StereoDelay.h offers filtered fractional delay and optional clocked lines. Bucket-brigade clock and compander behavior remain unverified.

I used the [January 2023 Moog manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) with the [verified reference hash](REFERENCE.md), and inspected the VST3 parameters, editor, MIDI path and DSP. Page numbers refer to printed pages. Available means a player can perform the stated task. Partial means limited range, coupled controls, a workaround, or unresolved behavior. Missing includes engine-only controls, even when the command-line instrument supports them. FL Studio features earn no credit. This first inventory groups related actions and excludes physical connectors as hardware, servicing and global setup. It does not certify the complete instrument or measure how closely it sounds like a Matriarch.

The [mixer measurement workflow](MIXER.md#predict-independent-mixer-recordings) now tests a single-input model against independent two-input recordings and [three- and four-input recordings](MIXER.md#test-three-and-four-oscillators). The packaged plugin passed the software controls. No controlled Matriarch captures have been supplied for this test.

The [single-take test](VOICE-PROBE.md) identifies candidate assignment behavior in two- and four-note modes. The packaged VST3 passed the [original software challenges](../evidence/voice-probe.txt) and the [four-voice rotation test](../evidence/rotation-probe.txt) with all three allocation orders and both restoration settings. Hardware recordings are still needed.

## What changed in 0.32

Manual settings 2.4 and 2.5 describe two transposition references and independent sequence playback. Both references are available. The hardware defaults to First note. Existing Bentriarch projects keep Middle C. Choose Independent to run the original notes and play over them. CV only implements the internal routing part of setting 1.8 by leaving the step modulation outputs available without playing the pattern through the oscillators. Enable Send arp / seq in I/O to route the same pattern as MIDI. Resume applies to keyed sequences.

[Tests](TESTING.md#independent-patterns) check direct notes, gate lifetime, pattern modulation and state. The new modes extend the existing sequencer tasks. No hardware comparison or coverage increase is implied.

## What changed in 0.31

External clock now supports step advance and tempo following with all 14 input resolutions in manual settings 2.1 and 3.1. [Pulse tests](TESTING.md#external-clock-input) cover steady timing and tempo changes. Bentriarch defaults to One step for compatibility. The hardware defaults to Clock with 4 PPQN. The internal clock output still follows steps and lacks a separate PPQN selector. This improves the existing division task without closing either hardware comparison.

## What changed in 0.30

Overlapping strikes of a pitch share one sounding key. The last matching release closes it, subject to sustain and Hold. The [MIDI tests](../evidence/overlap-host.txt) also cover duplicate keys during a fifth-note steal with recall enabled and disabled. The expected assignments follow our software policy. Hardware assignment and mixer calibration remain open.

## What changed in 0.29

All six utility rows can take a signal from the mixer, VCF 1 or 2, either wet delay channel or either pre-volume output. The same seven taps can control gain. VCF 2 can now drive VCF 1 using a utility row. The direct I/O choices remain forward-only. Feedback uses the previous frame and a bounded internal copy. See the [host and loop checks](TESTING.md). These additions extend the existing patching tasks and leave the two partial tasks open.

## What changed in 0.28

Flow adds mono priority, glide type and gate control as described in the manual under global settings 0.1–0.3. [Software pitch tests](../evidence/glide-host.txt) verify selection, pitch motion and release. Fixed rate and gated glide are manual options in Bentriarch. The hardware defaults to those two choices, while the plugin preserves Fixed time and ungated glide. The exponent and milliseconds per octave are software choices pending measurement.

The [extended solo tests](TESTING.md) exercise round-robin behavior and two-note unison. The expected targets come from the software model. Physical behavior during steals and releases still requires recordings, as does the mixer response. No checklist score change.

## What changed in 0.27

Bass Anchor and Wide Body 808 extend the production rack. [Mono playback tests](../evidence/anchor-host.txt) assess the software effect. Mixer calibration and note allocation remain partial. The checklist score stays the same.

## What changed in 0.26

The 4x audio option uses four oscillator samples per host frame for the six attenuated audio routes. Each connected input receives a filtered sum. The one-frame causal oscillator path remains. A symmetric low-pass adds 31.875 host samples of group delay in this branch. Controls and external signals interpolate between host samples. The 1× option preserves 0.25 behavior. The option affects audio only, leaving CV and the rest of the signal path at their existing rates. A route with a parallel dry copy may change phase relationships.

[High sine tests](../evidence/ring-host.txt) measure suppression of folded products. They do not measure the physical mixer or verify voice allocation. Alias rejection is finite, especially for external audio, nonlinear clipping or intense FM before the utility. No checklist score changes.

## What changed in 0.25

Each of three attenuators and three additional utility rows can drive one audio input alongside one CV destination. Selecting any output or trigger on attenuator 1 disconnects its normal feed into 2. Multiple rows sum into a destination. These extend tasks already counted under patching. See the [jack inventory](matriarch-jacks.csv) and [host tests](TESTING.md).

The audio branch uses oscillator samples averaged across the preceding frame, a 7 Hz DC blocker per audio destination, 4 ms gain smoothing and a fade when replacing a normal input. Audio-rate multiplication runs at the host sample rate. High sidebands can alias. The CV branch retains DC and its earlier control smoothing. Audio sums are clamped at ±2 before DC removal. This digital sum is a software extension. The routing still has no arbitrary audio feedback graph, physical voltage calibration or emulation of electrical loading.

## What changed in 0.24

A/B project recall and the automatable Tone control are software extensions. The [808 comparison](../evidence/tone.txt) checks the VST3 against its own saved sounds. It adds no evidence about a physical mixer or oscillator allocation.

## What changed in 0.23

The built-in factory sound selector, A/B editing and exported VST3 presets are workflow additions. They receive no Matriarch checklist credit. [Tests](TESTING.md) cover the in-plugin menu, preservation of recorded sequence data and preset recall.

## What changed in 0.22

The [Moog external processing demo](https://www.youtube.com/watch?v=oxZSZeqJBng) motivated a stereo input test and a separate pre-volume pair following the manual on p. 55. [External audio test](../evidence/external.txt) uses a trap drum bus without MIDI. Both the full output layout and a layout with only main and pre-volume enabled were checked. This bus is ordinary DAW audio. Hardware voltage and physical Eurorack control remain untested.

FM and PWM can use different sources on each oscillator. A 0.001 Hz dead band at the FM midpoint prevents small parameter conversion errors modulating pitch. [Independent host checks](../evidence/width-host.txt) verify state restore and the optional square and narrow pulse bias. [Measured harmonics](SAMPLED-REFERENCES.md) are a comparison to processed wavetables. This adds no credit for the two partial items.

## What changed in 0.21

More routes adds LFO reset, a separate noise sample per main cycle, both auxiliary waveforms, pedal and step outputs, rate modulation, and external step clock, reset and run. [Engine tests](../evidence/signals.txt) cover pulses and modulation. [Host tests](../evidence/signal-host.txt) detected CC11 timing differences within a buffer. [Steps](../build/Steps.wav) uses matched MIDI and [measured levels](../evidence/steps-demo.txt).

Internal CV uses normalized audio. Step pitch and velocity hold the last sounding note, including the final member of a chord. Clock out is a fixed internal 2 ms pulse per step. Through 0.30 the only external clock mode advanced one step per edge. Through 0.31 a playing sequence required a live or latched trigger key. The [sampled oscillator study](SAMPLED-REFERENCES.md) does not resolve the two remaining hardware comparisons.

## What changed in 0.20

The manual describes delay crossfading, self-oscillation, external timing, filter brightness and CV bend on pp. 32–35, 56 and in global settings 0.9–0.10. Bright and Dark add a wet-only endpoint, higher loop gain, AC coupling and separate brightness settings. [Impulse tests](../evidence/delay.txt) exercise sustained feedback and rejection of dry audio. The [host test](../evidence/package-check.txt) sends clock pulses through one input and an impulse through the other. [Tapped timing](../evidence/delay-host.txt) includes state recall at three sample rates.

The clock input uses normalized DAW audio. The delay can follow Arp tap or run on a separate tapped clock. Six divisions, three-second maximum, threshold, tone curves, feedback onset and slew are software choices. These earlier circuits use a filtered fractional delay. Bucket-brigade clock artifacts, noise and hardware calibration remain open. [Glass](../build/Glass-Delay.wav) compares two software settings. See [measured levels](../evidence/echo-demo.txt).

## What changed in 0.19

Hold, Tap, host tempo reset, swing, optional repeated endpoints and per-step chord velocity expand the existing performance tasks. Mixer gate hold allows experiments with note tails during paraphonic playing. [Independent host tests](TESTING.md) measure the packaged plugin. The two partial tasks still require instrument recordings to check voice allocation and mixer response.

## What changed in 0.18

Mix adds paired paraphonic unison with independent choices for release redistribution and stolen-note restoration. The [manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) describes these controls on pp. 68–69. The selected mode takes precedence over Flow allocation. Choosing Use Flow allocation restores the earlier policies and preserves old patches.

| Held keys in playing order | Osc 1 | Osc 2 | Osc 3 | Osc 4 |
|---|---|---|---|---|
| A | A | A | A | A |
| A B | A | A | B | B |
| A B C | A | A | C | B |
| A B C D | A | B | C | D |
| A B C D E | E | B | C | D |

Letters identify successive notes. These rows describe the software in Four notes mode. The three-key split and redistribution when adding a fourth key are interpretations that need hardware confirmation. With Update off, released slots fade out individually. With Update on, the remaining sounding keys fill the available slots. Recall prioritizes the most recently displaced held key. The legacy Stack all mode alternates A B A B when holding two notes in Four notes mode.

[Engine tests](../evidence/unison.txt) check the release cases and 80,000 randomized note transitions. [Host tests](../evidence/package-check.txt) check audible selection, update behavior and state recall. Use Pairs.mid from the reference kit to verify the same transitions on hardware. No hardware score has been added.

## What changed in 0.17

[Mix](MIXER.md) adds an optional asymmetric mixer model, pitch variance, manual drift, oscillator frequency range, hard-sync expansion, high-pass noise and a dedicated instrument feed. [Single and two-tone measurements](../evidence/mixer.txt) verify the software response. No controlled hardware recording has been compared. The mixer row remains partial.

## What changed in 0.16

The CV panel implements independent envelope triggers and end gates (manual pp. 27–28), three attenuators with a DC normal and summed output (pp. 40–44), pitch propagation (p. 16), separate filter and VCA control, and individual delay time and feedback routing. [Engine checks](../evidence/cv.txt) test signal paths at three rates. [Dusk](../evidence/cv-demo.txt) uses the packaged VST3 with the rack bypassed. These changes improve patching within the original 68 tasks. The two hardware comparisons remain open.

Control scaling, trigger thresholds, the attack latch in self-loop mode, smoothing and the delay time bend are software approximations. The envelope end gate is high when idle, including at initialization. CV uses internal sample values. No physical voltage or DC-coupled interface behavior has been verified. Attenuator outputs have a single selected modulation destination plus optional trigger connections. General audio mixing through attenuators and arbitrary feedback loops remain outside this implementation. Version 0.20 adds clock-division stepping by delay CV.

## What changed in 0.15

I/O adds seven replacement inputs plus mixer and filter taps. The [endpoint inventory](matriarch-jacks.csv) records these ten changes. The I/O panel routes forward. Use a CV utility for reverse paths starting in 0.29. External inputs and output taps depend on the host. The optional effects rack operates after the instrument on the main bus only and earns no hardware credit.

## What changed in 0.14

Mod adds rate, shape, pitch groups, wheel amounts and expression. Arp adds held-note patterns and step recording. Audio adds source switching, modulation of oscillator frequency and width, mixer gain modulation, host input and output taps. Wide filter expands the range and enables low-pass self-oscillation. [Performance checks](../evidence/performance.txt) cover voice allocation and isolated filter output.

The 28 newly available rows count specific tasks, including limited equivalents. Duplicate source selection supplies fan-out. The mixer can replace normal inputs. This does not implement every hardware patch, voltage range or feedback topology. Auxiliary waveforms are selected individually. Step capture stores chords and ratchets but does not store individual key velocities. The host must expose additional buses for separate audio. The 68 rows are unchanged.

## What changed in 0.13

Sound has a master sync gate and three independent follower links. The ordinary tuning range remains in effect during sync. Hardware-specific tuning expansion and spectral matching are still open. [Trap test](../evidence/trap.txt) covers a mono bass slide, buffer sizes, pitch and release. The sync comparison uses the same MIDI with a detuned second oscillator.

## What changed in 0.12

Sixteen more tasks are accessible in Flow. This counts host tempo divisions for the clock task. Clock inputs via physical patch cables, tap tempo and independent left-channel clock divisions are outside that row. Version 0.14 adds an opt-in extended filter mode.

## What the tests prove

- [Packaged VST3](../evidence/package-check.txt) passed discovery, audio recall and buffer sweeps at 44.1, 48 and 96 kHz. At 48 kHz, changing each of 26 Sound controls individually changed the render. That checks responsiveness. It does not verify the hardware range, taper or timbre.
- [Shared patch panel](../evidence/play.txt) passed cable editing in the standalone. The native editor test checks 72 empty routes. The host test checks one signed route and sample-identical recall. A six-by-twelve control matrix cannot substitute for the instrument's 90 inputs, outputs and mult points.
- [Migration tests](../evidence/plugin.txt) restored an edited 0.11 VST3 state into 0.32 after setting Drone. The audio matched sample for sample at all three test rates. This was a JUCE host test using the old binary. No FLP was opened.
- FL Studio on the target Mac, a physical MIDI controller and controlled hardware audio comparison remain untested.

## Remaining evidence for the 99% target

1. Compare voice assignment with a hardware capture. Use distinguishable oscillator pitches, press five notes in order, release an inner note first, then release the fifth. Repeat in duo and four-note modes with stealing, restoration and rotation variations. The software tests establish its own behavior only.
2. Measure saturation against the hardware. Sweep isolated and combined oscillator levels and record input-to-output gain, compression, harmonics and intermodulation before accepting a calibrated transfer function. The software saturator remains uncalibrated.
3. Verify the 90 listed endpoints against normal connections, signal ranges and global options before making any general parity claim. With 68 equal rows, even one partial misses 99%. FL Studio acceptance and matched listening tests are separate.

## Endpoint audit and reproduction

[Patch point inventory](matriarch-jacks.csv) lists all 49 inputs, 33 outputs and eight mult sockets from the manual (p. 90). The mapping describes internal software equivalents. A fixed signal path or a knob alone does not count as a patchable endpoint. Global options, electrical ranges and feedback paths still require review. Keep this inventory separate from the 68 playing tasks.

Run `python3 reference_clips.py` to create the [hardware MIDI test kit](../build/Bentriarch-Reference.zip). The included instructions specify the takes and settings. Run `bash run.sh` for the software regressions including [allocation, filter and mixer measurements](../evidence/performance.txt). The level sweep measures Bentriarch at drive 3. Hardware knob positions still need calibration against those levels.
