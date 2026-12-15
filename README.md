# Bentriarch Sound Lab · PM0.77 · 2026-12-13

## Bentriarch 0.77 · Apple Silicon · Pre-beta

[First session](docs/First-session.txt) · [Apple Silicon package](build/Bentriarch-0.77.0-Apple-Silicon.zip) · [Panel review](docs/TESTING.md#panel-control-review)

Open First session in the package and play Overpass - Beat.wav. The FX rack enters at 3.75 seconds. The folder includes the test preset, MIDI and an isolated reference for project recall.

[Filter comparison](build/Stages-Keys.wav) · [Atlanta beat](build/Stages-Beat.wav) · [Blind test](build/Stages-Keys-ABX.html) · [Provisional coverage](docs/PARITY.md#provisional-software-passes)

At 3.75 seconds the same chords repeat with Flow → Stage sat enabled. [Measurements](docs/MIXER.md#interstage-saturation)

[Ember Study trap beat](build/EmberStudy-Beat.wav) · [Isolated chords](build/EmberStudy-Keys.wav) · [Blind comparison](build/EmberStudy-Keys-ABX.html) · [MIDI and presets](build/Bentriarch-EmberStudy.zip)

At 3.75 seconds all four oscillator levels rise from 20% to 80% with playback loudness matched. [Mixer measurements](docs/MIXER.md#ember-study) · [Sustain reset fix](docs/TESTING.md#pedal-handoffs)

[Pendulum trap beat](build/Pendulum-Beat.wav) · [Bells](build/Pendulum-Bells.wav) · [Blind comparison](build/Pendulum-Bells-ABX.html) · [MIDI and presets](build/Bentriarch-Pendulum.zip)

At 3.75 seconds the aux square synchronizes the main LFO and delay through the first mult. The second sends the LFO to both filters. [Timing routes](docs/TESTING.md#shared-timing)

[Drift trap beat](build/Drift-Beat.wav) · [Isolated chords](build/Drift-Keys.wav) · [Blind test](build/Drift-Keys-ABX.html)

At 3.75 seconds the same MIDI repeats with **Mix → Organic drift** enabled. Both halves use six cents of drift. [Listening notes](docs/MIXER.md#organic-drift) · [19-note recording comparison](docs/REFERENCE.md#sustained-level-movement)

[Relay trap beat](build/Relay-Beat.wav) · [Bells](build/Relay-Bells.wav) · [Blind listening](build/Relay-Bells-ABX.html) · [MIDI, audio and presets](build/Bentriarch-Relay.zip)

At 3.75 seconds the same notes repeat with the mults connected. In **CV → Mults**, send Route 1 to Filter trigger and Amp trigger to articulate both envelopes together. The second mult adds movement to the filter. [Routing and tests](docs/TESTING.md#shared-envelope-triggers)

[Native panel at 2×](build/Panel-2x.png) · [Colour](build/Colour-Panel-2x.png) · [Printed scales study](build/Bentriarch-Scales.png) · [Blender material study](build/Bentriarch-Panel.png) · [Editable scene](build/Bentriarch-Panel.blend) · [Performance controls](evidence/lettering.txt)

The panel uses DIN Condensed for headings and DIN Alternate for the printed legends when installed, with a system fallback. The key tops, wheels and sustain caps use Blender artwork. Pressed keys cast shorter shadows.

The live controls use Blender renders for the turned caps, fluted grips, pilot lamps and powder coat. The angled study shows those materials at a larger scale. The playable panel keeps its front view and existing signal indicators.

[Analog research](docs/ANALOG-RESEARCH.md) · [Ladder beat](build/Ladder-Beat.wav) · [Isolated chords](build/Ladder-Keys.wav) · [Blind test](build/Ladder-Keys-ABX.html)

The offline test adds compression between filter stages at 3.75 seconds. The shipping filter remains unchanged. [Listening test method](docs/TESTING.md#filter-stage-listening-test)

[Kiln beat](build/Kiln-Beat.wav) · [Isolated keys](build/Kiln-Keys.wav) · [Blind comparison](build/Kiln-Keys-ABX.html) · [Audio, MIDI and presets](build/Bentriarch-Kiln.zip)

At 3.75 seconds the same phrase repeats with **Mix → HQ drive** enabled. Listen for changes in the high pulse chords between the hats. [Mixer measurements](docs/MIXER.md#hq-drive) · [Level matching](evidence/kiln.txt)

[Turnaround beat](build/Turnaround-Beat.wav) · [Isolated keys](build/Turnaround-Keys.wav) · [Blind comparison](build/Turnaround-Keys-ABX.html) · [MIDI, presets and audio](build/Bentriarch-Turnaround.zip)

At 3.75 seconds the same notes repeat with Voice Mode control enabled. CC94 changes a held chord from four notes to two, then mono and back to four. Choose **I/O → Panel CC input → Read 7 bit** for standard controller messages. CC95 switches Multi Trig. [Playing instructions](docs/VOICE-SWITCH.md) · [Host timing differences](docs/TESTING.md#voice-mode-switches)

[Filament trap comparison](build/Filament-Beat.wav) · [Isolated bells](build/Filament-Bells.wav) · [Blind comparison](build/Filament-Bells-ABX.html) · [Audio, MIDI and patches](build/Bentriarch-Filament.zip)

At 3.75 seconds the same phrase repeats with two mults connected. Oscillator 2 adds a metallic attack to oscillators 1 and 3. The auxiliary triangle and filter envelope vary their pulse widths. Open **Audio** and click a mult name to see its connections. In **CV → Mults**, disconnect a destination to restore its previous source. [Checks](docs/TESTING.md#oscillator-mult-destinations)

[Switchback beat](build/Switchback-Beat.wav) · [Isolated arpeggio](build/Switchback-Arp.wav) · [Blind comparison](build/Switchback-Beat-ABX.html) · [Presets, audio and MIDI](build/Bentriarch-Switchback.zip)

The 128 BPM arpeggio stays fixed. At 3.75 seconds the echoes start crossing between channels. Both halves use a 150 BPM delay with a dotted eighth on the left and an eighth on the right.

In **Stereo Delay**, press **Sync/Tap** to follow a clock. Turn **Time** for the right division and **Spacing** for the left. Hold **Sync/Tap** for 0.8 seconds, release and tap three steady beats for an independent tempo. Hold again to exit. **Ping Pong** sends feedback across the stereo field. [Panel](build/Delay-Panel.png) · [Timing checks](evidence/delay-panel.txt)

[Watch the cable flex](build/Bentriarch-Flex.mp4) · [Front panel gesture](build/Bentriarch-Plugs.mp4) · [Editable Blender scene](build/Bentriarch-Plugs.blend) · [Artwork](artwork/Plugs.png) · [Checks](evidence/blender-plugs.txt)

Drag a plug slowly away from its socket in **Panel** or **Patch**. The barrel tips forward and the gold pin emerges. The cable bends below the sleeve. Release over a compatible socket to move the connection. The sound stays on the original route until release.

[Staircase trap comparison](build/Staircase-Beat.wav) · [Solo chords](build/Staircase-Keys.wav) · [Blind test](build/Staircase-Beat-ABX.html) · [MIDI and patches](build/Bentriarch-Staircase.zip)

**Steps** in Modulation now follows the arpeggiator clock. Listen for the filter accents moving later between beats at 3.75 seconds. The chord timing stays fixed. [Checks](docs/TESTING.md#staircase-timing)

[Ripple trap comparison](build/Ripple-Beat.wav) · [Solo keys](build/Ripple-Keys.wav) · [Blind test](build/Ripple-Beat-ABX.html) · [Presets and MIDI](build/Bentriarch-Ripple.zip)

In **CV**, use **Patch sources** in the input and gain menus to feed Clock Out or any utility output into another row. Ripple turns a held chord into a sixteenth-note pulse at 3.75 seconds. [Routing and listening checks](docs/TESTING.md#utility-links-and-ripple)

[Graphite](build/Patched-Panel.png) · [Colour panels](build/Colour-Panel.png) · [Patch bay](build/Patch.png) · [Front panel gesture](build/Bentriarch-Front.mp4) · [Watch a cable move](build/Bentriarch-Repatch.mp4)

**Panel** opens the ten-module instrument with 49 keys. Click a source and destination to patch them, then adjust the signed depth above Output. Click Panel again for the compact layout. The same parameters appear on the detail pages.

In **Patch**, drag across the top row to change a source. Drag down to add another destination. To change the other end, drag a lower plug to a new destination. The old route stays active while you drag. Release to move its signed depth and let the cable settle. Undo moves it back. Select the source first when several cables share the same socket. To adjust depth, drag the middle of the lead.

Click the three bars beside Bentriarch for colour-coded panels. The finish lasts for the lifetime of the instrument instance. The eight main dials accept arrow keys when focused. [Editor tests](docs/TESTING.md#panel-and-cable-tests) cover both finishes and signed plug moves.

[0.60 filter switching](evidence/filter-switch.txt) extends the six-millisecond fade to the individual filter outputs, including cables to the VCAs and delay.

Overall Matriarch equivalence is unmeasured. The [audit](docs/PARITY.md) separates 68 broad playing tasks, 55 global settings and 90 patch points. The 99% beta threshold is still open.

[First FL Studio and Juno session](docs/FL-STUDIO-CHECK.md) · [Installation and detailed test guide](docs/Mac-test.txt)

[Trill presets and MIDI](build/Bentriarch-Trill.zip) · [Keys](build/Trill-Keys.wav) · [Beat](build/Trill-Beat.wav) · [Blind test](build/Trill-Keys-ABX.html)

[Trill](docs/TRILL.md) demonstrates stolen voice restoration over a held chord. Listen for the low notes at 2.7 and 6.45 seconds.

[Playing defaults and Strata presets](build/Bentriarch-Strata.zip) · [Trap beat](build/Strata-Beat.wav) · [Isolated slides](build/Strata-808.wav) · [Blind test](build/Strata-808-ABX.html)

**Playing defaults** adapts nine settings including gated fixed-rate glide, seven-semitone oscillator tuning and grid timing. This [optional starting patch](docs/PLAYING-DEFAULTS.md) is a separate download for 0.59. Strata repeats the same MIDI at 3.75 seconds with these settings applied.

[Cinder beat](build/Cinder-Beat.wav) · [Isolated bass](build/Cinder-808.wav) · [Blind comparison](build/Cinder-808-ABX.html) · [Presets, MIDI and audio](build/Bentriarch-Cinder.zip)

**Cinder** uses the same 808 on both sides. The second pass at 3.75 seconds moves from the symmetric mixer to an asymmetric curve over one bar. Enable Morph mixer in FX to control the transition with Tone A to B. [Guide](docs/TESTING.md#morph-mixer) · [Checks](evidence/mixer-morph.txt)

[Flare beat](build/Flare-Beat.wav) · [Isolated chords](build/Flare-Chords.wav) · [Blind test](build/Flare-Beat-ABX.html) · [Presets, MIDI and audio](build/Bentriarch-Flare.zip)

**Flare** turns a sustained chord into a rhythm. At 3.75 seconds the sequencer takes over the amp and opens the filter on accented steps. Each envelope now accepts all six utility rows. [Patch guide](docs/TESTING.md#envelope-trigger-routes) · [Checks](evidence/gate-routes.txt)

[Slip beat](build/Slip-Beat.wav) · [Isolated bass](build/Slip-808.wav) · [Blind test](build/Slip-808-ABX.html) · [Presets and audio](build/Bentriarch-Slip.zip)

**Slip** plays two bars with separate attacks, then repeats at 3.75 seconds with five tied slides. In Arp, record overlapping mono notes or press Tie between steps. Shift-click Tie to extend the last note or chord. [Playing guide](docs/TESTING.md#sequencer-ties) · [Checks](evidence/sequence-ties.txt)

[Fathom beat](build/Fathom-Beat.wav) · [Isolated 808](build/Fathom-808.wav) · [Blind test](build/Fathom-808-ABX.html) · [Two presets, MIDI and audio](build/Bentriarch-Fathom.zip)

**Fathom** holds the first two bars steady. At 3.75 seconds, Tone A to B sweeps from a dry stereo bass to a parallel filter patch with Weight and Bite. Select FX → Deep Tone to move the filter modes, resonance, tracking, both envelopes, oscillator levels and noise with the same gesture. [Performance guide](docs/TESTING.md#deep-tone) · [Checks](evidence/deep-tone.txt)

[Three-pass blind test](build/Repeat-055-final/Listen.zip) · [Recording kit](build/Bentriarch-Reference.zip) · [Method and scoring](docs/TESTING.md#repeat-listening-test)

The listening example compares software takes and checks how much of a difference survives fine tuning. The hardware test uses three independent recordings and reserves the last pass for listening.

[Lilt beat](build/Lilt-Beat.wav) · [Isolated arpeggio](build/Lilt-Arp.wav) · [Blind test](build/Lilt-Arp-ABX.html) · [MIDI, presets and audio](build/Bentriarch-Lilt.zip)

**Lilt** switches from straight sixteenths to triplets at 3.75 seconds. Route 1 sends an auxiliary square wave to both Step clock and Delay sync. [Patch instructions](docs/TESTING.md#utility-clocks-and-gates) · [Results](evidence/clock-routes.txt)

[Kiln beat](build/Kiln-Beat.wav) · [Solo 808](build/Kiln-Bass.wav) · [Blind test](build/Kiln-Bass-ABX.html) · [MIDI, presets and audio](build/Bentriarch-Kiln.zip)

**Kiln** repeats at 3.75 seconds with lower saturation limits and an earlier knee. Both software takes keep Drive and Taper fixed. [Adjust the curve or fit a preset](docs/MIXER.md#fit-a-mixer-preset) · [Results](evidence/mixer-profile.txt)

**Live voice changes** preserve a fading chord when switching voice count. You can also enable recall while holding a chord without moving the sounding notes between oscillators. [Play the test](docs/TESTING.md#live-voice-changes) · [Results](evidence/live-assignment.txt)

[Patina beat](build/Patina-Beat.wav) · [Bells only](build/Patina-Bells.wav) · [Blind comparison](build/Patina-Bells-ABX.html) · [Presets, MIDI and audio](build/Bentriarch-Patina.zip)

**Patina** plays the same two bars twice. At 3.75 seconds the bells switch from Bright to BBD bright. Listen for the change in treble on the repeats. Both versions use Bentriarch. [Clocked delay guide](docs/TESTING.md#clocked-stereo-delay) · [Results](evidence/bucket-delay.txt)

[Relay beat](build/Relay-Beat.wav) · [Arpeggio alone](build/Relay-Arp.wav) · [Blind comparison](build/Relay-Arp-ABX.html) · [Presets, MIDI and audio](build/Bentriarch-Relay.zip)

**Relay** keeps the arpeggiator at 128 BPM. At 3.75 seconds the echoes slow to 96 BPM. Listen between the chords. In **Flow → Stereo Delay**, tap three steady quarter notes to set an independent tempo. Choose Arp / Tap to relink. Long extends host divisions and positive Time CV in Free mode to three seconds. [Timing guide](docs/TESTING.md#independent-delay-tap) · [Results](evidence/delay-tap.txt)

[Prism beat](build/Prism-Beat.wav) · [Bells only](build/Prism-Bells.wav) · [Blind comparison](build/Prism-Bells-ABX.html) · [Presets, MIDI and audio](build/Bentriarch-Prism.zip)

**Prism** repeats the bell line at 3.75 seconds with two mults connected. One sends the filter envelope to both cutoff inputs and delay mix. The other combines two oscillators and feeds both filter inputs. Open **CV → Mults** to change any of the eight sockets. [Routing guide](docs/TESTING.md#parallel-audio-and-cv-routing) · [Tests](evidence/mults.txt)

[Taper beat](build/Taper-Beat.wav) · [808 alone](build/Taper-Bass.wav) · [Blind comparison](build/Taper-Bass-ABX.html) · [Presets, MIDI and audio](build/Bentriarch-Taper.zip)

**Taper** plays the 808 twice. At 3.75 seconds the oscillator levels start driving the asymmetric mixer harder. In Mix, choose Asymmetric and lower Taper from 3.00 to 1.12. Monitor quietly as this raises the gain of partially open inputs. The audio files are level matched. [Adjustment guide](docs/MIXER.md#adjust-the-level-taper) · [Tests](evidence/taper.txt)

[Rotation beat](build/Rotation-Beat.wav) · [Chords only](build/Rotation-Solo.wav) · [Blind comparison](build/Rotation-Solo-ABX.html) · [Both presets, MIDI and audio](build/Bentriarch-Rotation.zip)

**Rotation** starts with Stack all. At 3.75 seconds the same keys play with Reset, the new Initial saw default. Listen for the saw, triangle, square and sine entering one by one. A fifth note takes the oldest pitch. Choose **Flow → Stack all** for the previous starting sound. [Voice tests](docs/TESTING.md#initial-voice-allocation) · [Results](evidence/rotation.txt)

[Halo beat](build/Halo-Beat.wav) · [Lead only](build/Halo-Lead.wav) · [Blind lead comparison](build/Halo-Lead-ABX.html) · [Both presets, MIDI and audio](build/Bentriarch-Halo.zip)

**Halo** uses the filters alone to play a melody. At 3.75 seconds the high-pass filter enters an octave above the low-pass filter. Both inputs are silent. Enable **Flow → Res boost** to try it. Start with low monitoring volume. [Filter tests](docs/TESTING.md#filter-self-oscillation) · [Results](evidence/resonance.txt)

[Chime beat](build/Chime-Beat.wav) · [Bells only](build/Chime-Bells.wav) · [Blind bell comparison](build/Chime-Bells-ABX.html) · [Two presets, MIDI and audio](build/Bentriarch-Chime.zip)

**Chime** repeats Glass at 3.75 seconds with an envelope shaping the bell attack through linear FM. The Audio page now accepts any of the six CV rows as an FM or PWM source. **Free-running wave outputs** keeps the optional oscillator buses active after release while the host processes audio. Leave it off for the original envelope-shaped outputs. [Patching and tests](docs/TESTING.md#oscillator-wave-outputs-and-utility-modulation) · [Results](evidence/wave-patch.txt)

[Bias beat](build/Bias-Beat.wav) · [808 solo](build/Bias-Bass.wav) · [Blind bass comparison](build/Bias-Bass-ABX.html) · [MIDI, preset and audio](build/Bentriarch-Bias.zip)

**Bias** plays the same 808 twice. At 3.75 seconds **Mix → DC mix** lets the Noise input add a steady positive offset before saturation. Listen for changes in the bass harmonics. The stereo output filters DC. The raw Mixer tap preserves the offset for measurement. [Patching guide](docs/MIXER.md#using-a-control-voltage-at-the-mixer) · [VST3 tests](evidence/mixer-dc.txt)

[Lift beat](build/Lift-Beat.wav) · [Chord solo](build/Lift-Solo.wav) · [Blind chord comparison](build/Lift-Solo-ABX.html) · [Preset, MIDI and audio](build/Bentriarch-Lift.zip)

**Lift** plays five keys on four oscillators. Listen for the chord decay on beat three. The second pass starts at 3.75 seconds with **Mix → Release chord** enabled. All sounding pitches now follow the shared envelope if every held key lifts on the same sample. The switch starts on in new patches. Saved projects from 0.43 and earlier keep their previous behavior. [Release tests](docs/TESTING.md#chord-release) · [Results](evidence/chord-release.txt)

[Run beat](build/Run-Beat.wav) · [Bass only](build/Run-Bass.wav) · [Blind beat comparison](build/Run-Beat-ABX.html) · [Underpass preset and audio](build/Bentriarch-Run.zip)

**Run** plays two bars at 128 BPM twice. At 3.75 seconds the bass switches from Clock to Clock + Run. Listen for the break on beat four and the restarted bass phrase. Both passes use live MIDI timing on a Mac with the same backing. See [MIDI clock setup](docs/TESTING.md#virtual-midi-clock) and [host evidence](evidence/midi-clock.txt).

[Fine beat](build/Fine-Beat.wav) · [Bells only](build/Fine-Bells.wav) · [Blind listening](build/Fine-Beat-ABX.html) · [Glass preset, controller captures and audio](build/Bentriarch-Fine.zip)

In **I/O → Panel CC**, set a source to Send 14 bit and a receiver to Read 14 bit. Route MIDI one way. Try Osc 2 tune or Delay time. Fine plays the same Glass phrase with a +1 cent target, first at 7 bits, then at 14 bits after 3.75 seconds. [Controller map](docs/TESTING.md#panel-controller-messages) · [Verification](evidence/panel-cc.txt)

[Neutral beat](build/Neutral-Beat.wav) · [Bells only](build/Neutral-Bells.wav) · [Blind listening](build/Neutral-Beat-ABX.html) · [Tuning file, preset, MIDI and audio](build/Bentriarch-Neutral.zip)

In **Mix**, select a user table and use **Load .syx** to import a tuning. Table 0 stores equal temperament. In Neutral, the same Glass phrase repeats after 3.75 seconds with every A raised 50 cents. That puts the third above F♯ halfway between minor and major. The accompanying preset includes the tuning in Table 1. [Setup](docs/TESTING.md#tuning-tables) · [Verification](evidence/scales.txt)

[Switch beat](build/Switch-Beat.wav) · [Bass alone](build/Switch-Bass.wav) · [Blind listening](build/Switch-Beat-ABX.html) · [Two saved sequences, MIDI and audio](build/Bentriarch-Switch.zip)

Select saved sequences 1–12 with MIDI or host programs. **I/O → Receive programs** starts on. Enable **Send programs** to control another instrument when switching saved patterns. In Switch a program message arrives one beat before bar two. The first pass changes immediately. At 3.75 seconds the phrase repeats with **Queue** on so the first pattern finishes its bar. [Details](docs/TESTING.md#sequence-program-changes) · [Verification](evidence/programs.txt)

[Touch beat](build/Touch-Beat.wav) · [Bells alone](build/Touch-Bells.wav) · [Blind listening](build/Touch-Beat-ABX.html) · [Four Glass presets, MIDI and comparisons](build/Bentriarch-Touch.zip)

**Mod → Key curve** shapes new strikes. Linear passes the original velocity, Base adds a gentle S curve, Hard needs a firmer strike and Soft lifts light notes. In Touch the same phrase switches from Hard to Soft at 3.75 seconds. **I/O → Send wheels** routes pitch bend and CC1 independently of notes. [Details](docs/TESTING.md#keyboard-expression) · [Verification](evidence/expression.txt)

[Relay beat](build/Relay-Beat.wav) · [Bass only](build/Relay-Bass.wav) · [Blind test](build/Relay-Beat-ABX.html) · [MIDI, presets and audio](build/Bentriarch-Relay.zip)

In **I/O → MIDI OUT**, select a channel and send keys, the arp or sequence, or both. Both sends start off. Route the output to a second instrument in a host that accepts VST3 note events. For a silent sequence source choose Independent and CV only and leave the live keyboard idle. Relay plays the captured Underpass pattern on Weight 808, then Wide Body 808 at 3.75 seconds. [Verification](evidence/midi-output.txt)

[Timing in a beat](build/Grid-Beat.wav) · [Arpeggio alone](build/Grid-Arp.wav) · [Blind test](build/Grid-Beat-ABX.html) · [Preset and MIDI pack](build/Bentriarch-Grid.zip)

The same early chords play twice. At 3.75 seconds **Lock keys to grid** makes the arpeggio wait for the next sixteenth. In I/O you can also set **Clock Out** to 1–12, 24 or 48 pulses per quarter note and enable **Always send**. This is an optional stereo bus. Route one side to a clock input at unity and keep it out of the master mix and speakers. [Two-instance tests](evidence/clock-output.txt) · [Setup and timing](docs/TESTING.md#master-clock-output-and-key-timing)

[Split performance](build/Mirror-Beat.wav) · [Isolated chords](build/Mirror-Keys.wav) · [Blind listening](build/Mirror-Beat-ABX.html) · [Presets, MIDI and audio](build/Bentriarch-Mirror.zip)

Select a MIDI input channel on CV. Under More routes use Follow active to send keyboard pitch, velocity and gate to both groups of outputs while idle. Start a pattern and it takes over both groups. Separate keeps the signals independent. Choose Keys to steps or Steps to keys for one direction.

The 128 BPM performance uses two instances on separate channels. The chords repeat at 3.75 s with the running pattern now moving both filters. [Routing tests](evidence/mirror.txt) · [Levels](evidence/mirror-beat.txt)

[Resume in a beat](build/Resume-Beat.wav) · [808 only](build/Resume-Solo.wav) · [Blind comparison](build/Resume-Beat-ABX.html) · [Download the preset, MIDI and audio](build/Bentriarch-Resume.zip)

On the Arp page select a sequence. **Resume** continues at the next step on a fresh key press. **Queue** finishes the current cycle before playing a different sequence. **No repeats** appears with Random and avoids repeating the previous note or chord when possible. All three start off.

In the comparison the first pass restarts the bass on every trigger. The second pass starts at 3.75 s with Resume enabled. Listen for the space under the drums at 4.92 s when the second trigger hits two rests. [Test results](evidence/resume-beat.txt)

[808 bend in the beat](build/Bend-Beat.wav) · [Bass only](build/Bend-Solo.wav) · [Blind test](build/Bend-Beat-ABX.html) · [MIDI](build/bend/Bend.mid)

Load Wide Body 808 and open Mod. The same two bars play first with Pitch bend at 2 st and again at 3.75 s with 12 st. For a positive-only square, select Square and turn on Unipolar square. Extend the auxiliary rate through CV to 620 Hz. In Mix enable Apply HP to Noise Out and S/H to hear the noise filter in modulation sources. [Verification](evidence/modulation-ranges.txt)

In CV, Link cutoff CV sends Cutoff 1 to both filters when Cutoff 2 is empty. Any Cutoff 2 connection breaks the link. Projects saved through 0.32 keep the inputs independent. [Verified renders](evidence/cutoff-link.txt).

[Apple Silicon VST3 development package](build/Bentriarch-0.77.0-Apple-Silicon.zip) · [Host tests](evidence/package-check.txt) · [Matriarch comparison](docs/PARITY.md)

[Independent host tests](docs/TESTING.md) · [Measured results](evidence/independent-hosts.txt)

[Play over a bass sequence](build/Independent-Beat.wav) · [Isolated part](build/Independent-Keys.wav) · [Hear the filter sequence](build/Independent-Motion.wav) · [Download both presets, MIDI, stems and blind tests](build/Bentriarch-Independent.zip)

**Underpass** runs a two-bar bass line at 128 BPM. At 3.75 seconds the comparison repeats with live keys over the bass. **Afterglow** uses a second instance to move two filters with Step gate and Step pitch. In its comparison the movement starts at 3.75 seconds. [Measurements](evidence/independent-beat.txt) cover both demos. The two patches are in a separate performance pack. Load them on new instances because VST3 presets replace the recorded sequences.

In **Arp**, choose a sequence. **Middle C** plays the original pitches on MIDI 60. **First note** makes the first recorded pitch follow your trigger key. **Independent** starts on Run and leaves the keyboard available. The four oscillators, filters and envelopes are shared. **CV only** disconnects the pattern from the notes while keeping its modulation sources active. Live keys play directly. Run controls playback independently of the DAW transport. Cycle Run after All Notes Off to resume an independent loop.

[Clock pack with stems and presets](build/Bentriarch-Clock.zip) · [Clocked trap beat](build/Clock-Beat.wav) · [Arpeggio solo](build/Clock-Solo.wav) · [Blind beat test](build/Clock-Beat-ABX.html) · [Clock tests](docs/TESTING.md#external-clock-input)

**Steps in motion** plays sixteenths, then eighth-note triplets at 3.75 s. Both passes use a 128 BPM external clock with 24 pulses per quarter note (PPQN). Load the patch, feed the [pulse track](build/clock/Clock-24PPQN.wav) to the instrument input at unity and play the [chord MIDI](build/clock/Clock-Chords.mid). Keep the pulse track out of the master mix. Under CV > More routes, choose External L for Step clock and 24 PPQN for External clock. Change Division in Arp.

[Hear a chord grow in a beat](build/Voicing-Beat.wav) · [Solo](build/Voicing-Solo.wav) · [Rolling chord MIDI](build/voicing/Voicing.mid) · [Blind test](build/listening/11-Voicing-Beat.html)

Load **Dusk detuned** in Four notes mode. The first pass uses Reset with one oscillator per key. At 3.75 seconds Paired + update starts with all four oscillators on the low F♯, then divides them as you add notes. Listen to the low note as you lift the upper keys. The same four oscillators regroup on it. Both versions run through the same shared filters.

[Overlapping 808s](build/Overlap-Beat.wav) · [Blind test](build/Overlap-ABX.html) · [Piano roll MIDI](build/overlap/Overlap.mid) · [Host checks](evidence/overlap-host.txt)

The first two bars use 0.29. At 3.75 seconds 0.30 plays the same Wide Body 808 part. Listen for the low F♯ after the first retrigger. Overlapping copies now ring until the last matching key release. Sustain follows the MIDI channel. All Notes Off still resets the entire instrument.

[Offline blind listening kit](build/Bentriarch-Listening.zip) · [Start the beat test](build/listening/03-Beat.html) · [Hardware capture MIDI](build/Bentriarch-Reference.zip) · [Comparison protocol](docs/ABX.md)

The standalone listening kit adds result export to twelve software comparisons. Extract the ZIP and open a single HTML file in a desktop browser. Play each clip to the end and choose the match for X. Save results after the 12th trial.

[Single-take voice assignment test](docs/VOICE-PROBE.md) · [Recording checklist](build/Reference/Voice%20checklist.csv) · [Two-note blind control](build/Probe-Duo.html) · [Four-note blind control](build/Probe-Four.html) · [Rotation blind control](build/Probe-Rotation.html)

[Probe-Rotation](docs/VOICE-PROBE.md#round-robin-and-restoration) tests which oscillator takes an open slot and which stolen pitches return. The Probe MIDI files separate the four oscillators by octave. One mono recording per setting lets the analyzer predict what should happen when two keys lose their voices and both become eligible to return. The blind controls use two software performances.

[Three- and four-oscillator mixer tests](docs/MIXER.md#test-three-and-four-oscillators) · [Four-oscillator blind control](build/Mixer-4-ABX.html)

[Mixer calibration protocol](docs/MIXER.md#predict-independent-mixer-recordings) · [Recording checklist](build/Reference/Mixer%20checklist.csv) · [Software validation](evidence/mixer-validation.txt)

[Glass Return in a beat](build/Return-Beat.wav) · [Solo bells](build/Return-Bell.wav) · [Blind beat test](build/listening/09-Return-Beat.html) · [Host measurements](evidence/returns-host.txt)

Load **Glass Return** and open CV. The left and right delay outputs feed the Noise input at 85% and 65%. The mixer and filters color each return before the next pass through the delay. Pull both Amount knobs to zero to hear Glass dark echo. Both examples switch at 7.5 seconds.

Each Input and Gain CV menu includes a Returns section with the mixer, individual filters, wet delay channels and pre-volume stereo outputs. In the host, the separate Input return and Gain return parameters take precedence over the original selectors. Direct restores the original selector. This keeps existing automation ranges intact. Choosing a normal source in the plugin clears its return.

**Start with Amount at zero and monitoring low.** A closed loop can sustain a tone after a key lifts. Turn down the return amounts and delay feedback to stop it. A utility replaces the selected input. To mix a return with a dry signal, use a spare mixer channel. The feedback copy is limited to ±1 and delayed by one frame. The 4x audio filter adds about 32 frames, which can shift feedback pitch. These limits apply to the internal return path. They do not limit the final output.

[Hear the glide comparison](build/Glide-Beat.wav) · [Play blind](build/listening/07-Glide.html) · [MIDI](build/glide/Slides.mid) · [Flow controls](build/Flow.png)

In Mono, open **Flow** and choose Last note, Low note or High note. Hold the root and play above it. Low note keeps the bass on the root. High note lets the upper melody take over. The same menu controls allocation in Duo and Four notes unless Mix unison is active.

Try Wide Body 808 at 128 BPM with Legato glide and Gated glide on. The comparison uses 185 ms of Glide and starts with Fixed rate. At 3.75 s the same phrase repeats with Exponential. [Both mixes](evidence/glide-beat.txt) measure −20 LUFS. Fixed time takes the displayed duration for each interval. Fixed rate uses that time per octave. Exponential covers more of the distance at the start. Gated glide freezes the slide during the release tail. The new choices are optional and older patches keep their settings.

[Hear the 808 in a beat](build/Anchor-Beat.wav) · [Solo and mono playback](build/Bass-Anchor.wav) · [Blind beat comparison](build/listening/06-Anchor-Beat.html) · [Levels](evidence/anchor.txt)

Load **Wide Body 808** and open FX. Bass Anchor takes the mono low end from before chorus, reverb and stereo width. At 160 Hz it keeps more of the fundamental when the stereo output folds down to mono. It changes phase near the crossover and cannot restore cancellations earlier in the synth. It defaults to Off. The beat switches from Off to 160 Hz at 3.75 s. The two mixes use identical accompaniment and are loudness matched.

[Hear the 1× and 4× bells](build/Ring-Bells.wav) · [Blind comparison](build/Ring-ABX.html) · [High-note tests](evidence/ring-host.txt) · [CV panel](build/Routes.png)

**4x audio** is on by default for new patches. The switch is on both pages of CV. It processes the six Audio Out branches at four times the session rate, which reduces the extra tones that can appear when two high oscillators multiply. The first 3.75 seconds use 1×, followed by the same MIDI with 4×. This is a bright saw and square variation on Glass Alloy.

The utility filter adds about 32 samples to those paths. If you blend a routed oscillator with its dry signal, check the phase by ear. A saved 0.25 patch with an active audio connection opens at 1×. If a project had all these routes off when saved and turns them on later with automation, turn 4x audio off for the earlier sound.

[Hear both bells in the beat](build/Alloy-Beat.wav) · [Blind full mix test](build/Alloy-Beat-ABX.html) · [Mix levels](evidence/alloy-beat.txt)

[Listen to Glass and Glass Alloy](build/Glass-Alloy.wav) · [Blind bell comparison](build/Alloy-ABX.html) · [Routing panel](build/Routes.png) · [Measurements](evidence/alloy.txt)

Select **Glass Alloy** and open **CV**. Attenuator 1 multiplies oscillator 2 by oscillator 3 and sends the result to Mixer 2. Attenuator 2 shapes oscillator 3 with the filter envelope and feeds Mixer 3. Switch both Audio Out menus to Off to hear the original Glass patch. The loudness-matched recording switches from Glass to Glass Alloy at 3.75 seconds.

Each row in CV and More routes has separate CV Out and Audio Out menus. Choose one of four mixer channels, Noise, either filter, either VCA or either delay input. An audio connection replaces the selected input even at zero gain. Multiple rows assigned to the same input add together. Audio Out takes priority over Audio and I/O until disconnected. Direct delay inputs bypass the usual VCA gate and can keep sounding after note release.

[Hear the Tone sweep](build/Tone-808.wav) · [Blind 808 test](build/Tone-ABX.html) · [Rendered measurements](evidence/tone.txt)

Choose After Hours 808 on A and Weight 808 on B. Set B’s cutoff to 2060 Hz. Switch to A and automate **Tone A to B** from 0% to 100% over one bar. The example plays two bars at a fixed setting and repeats at 3.75 seconds with the sweep. Both clips use the same MIDI at 128 BPM.

With Deep Tone off, Tone moves cutoff and rack EQ frequency logarithmically. It blends resonance, spacing, mixer drive, delay mix and feedback, the rack controls and rack bypass. The knobs edit the selected side. Tuning, oscillator levels, envelopes, the second independent resonance, filter range, delay clock, routing and sequencer stay on that side. Click A or B for the full sound at that end. Use Copy or select a sound to initialize a pair in older projects. Automation runs at host block boundaries.

[Listen to five matched pairs](build/Factory-Reel.wav) · [Track timings](evidence/factory-reel.txt) · [Sound browser](build/Patched-Panel.png) · [Preset tests](evidence/factory.txt) · [Future design priorities](docs/NEXT.md)

Choose one of 20 factory patches or Initial saw. The built-in menu changes parameters without erasing recorded sequences. Switching patches disarms recording. The star marks a modified sound. To compare edits, select a sound on A, copy A to B and switch to B before editing. The host now saves both sides, the selected side, the Tone position and the shared sequences. The switch changes parameters without restarting the engine. Existing notes, delay tails and modulation phases can affect the first moments after a change.

The release includes a Factory sounds folder with matching MIDI and .vstpreset files. Try After Hours 808 and Weight 808 with the same bass MIDI. Their first note enters after two bars. Use 128 BPM for After Hours and 144 BPM for Night Shift. Steps and Steps in motion accept a held chord. A host-imported preset recalls full state including empty sequences, so use a fresh instance for those files.

[External trap drums](build/External-Drums.wav) · [Pulse width comparison](build/Width.wav) · [Blind width test](build/Width-ABX.html) · [Measurement notes](docs/SAMPLED-REFERENCES.md)

Audio now gives each oscillator its own FM and PWM source. Follow FM keeps previous assignments. Choose Off for no additional width signal from that row. The global modulation wheel can still drive width. In Mix, Offset square & pulse applies a small fixed bias before PWM limiting. It defaults off. Width.wav switches to the offset pair at 7.5 seconds.

External-Drums.wav switches from the dry drum bus to the processed loop at 7.5 seconds. To try it in a host that supports audio input on instruments, activate the External stereo bus. Select External L and External R for VCF 1 and VCF 2 in I/O. Set Flow to stereo LP and Drone. The optional Pre-volume stereo bus carries the post-delay signal before Volume and the FX rack. Monitor one pair at a time to avoid doubling. Muting the main output with Volume leaves this pair live.

[Stepped trap arpeggio](build/Steps.wav) · [Blind test](build/Steps-ABX.html) · [Routing panel](build/Routes.png) · [Sampled oscillator analysis](docs/SAMPLED-REFERENCES.md)

CV > More routes adds three signed routes alongside the three attenuators. Use Step gate for LFO sync with Main rate at minimum and send Sample & hold to the two cutoffs. Independent auxiliary triangle and square, step pitch, velocity, gate, clock and Expression (CC11) are available for both Input and Gain CV. Arp speed modulates the internal free rate or selects adjacent divisions with internal or PPQN timing. To return to the original controls, select Attenuators. Both pages remain active.

In One step mode, Step clock accepts one pulse per step on External L or R with a rising threshold of 0.36 and rearming below 0.18. Set Run on and play a chord. The first pulse advances the pattern. The preceding pulse interval controls subsequent gate and ratchet lengths. Step reset above 0.25 restarts immediately and holds playback on step one until released. Run gate replaces the Run button above 0.36 and disarms below 0.1, returning to direct keyboard playing. External settings need an enabled stereo input bus. These thresholds refer to normalized audio.

[Glass delay comparison](build/Glass-Delay.wav) · [Blind ABX test](build/Delay-ABX.html) · [Delay tests](evidence/delay.txt)

In Flow, Classic preserves additive repeats. Bright and Dark crossfade to echoes only at full Delay. Start with Feedback low. These two settings can sustain a loud tone at high feedback. Reduce Feedback to clear it. The Glass comparison switches from Classic to Dark at 7.5 seconds and also changes from approximate free timing to synchronized divisions. Both excerpts are Bentriarch.

Mix > Mixer gate hold keeps a released oscillator audible for up to 125 ms while another key remains held. Start with Four notes and Reset. The default is 0 ms.

[Hear a held bass note return](build/Held-Key.wav). The same phrase plays with Paired at 0 s and Update + recall at 6 s. Five notes compete for four oscillators. In the second pass the low key comes back as you release the higher ones. Listen around 4.5 s and 10.5 s. [Measured levels](evidence/held-key.txt) come from `build/qa/venv/bin/python paired_demo.py /path/to/Bentriarch.vst3` after generating the reference MIDI.

In Mix, use Unison to choose paired voicing for Duo or Four notes. Update redistributes remaining notes when a key lifts. Recall allows an older, still-held key to return after a steal. Choose Use Flow allocation for the existing modes. [Voice tests](evidence/unison.txt) · [Reference MIDI and recording instructions](build/Bentriarch-Reference.zip)

[Mixer and tuning comparison](build/Mixer-and-tuning.wav) · [Mix panel](build/Mix.png) · [Controls and measurements](docs/MIXER.md)

Mix adds optional asymmetric saturation, per-note variance, drift, a tuning span for oscillators 2–4, sync expansion, noise high-pass and an extra instrument input. The default remains Symmetric. Compare the [808 mixer models](build/Mixer-ABX.html) and [chord tuning](build/Tuning-ABX.html) separately. Rebuild using PluginCheck modes `atlanta` and `mix` followed by `.venv/bin/python mix_compare.py`.

[Dusk CV comparison](build/Dusk-CV.wav) · [CV panel](build/CV.png) · [Routing checks](evidence/cv.txt)

CV routes three bipolar attenuators. Select DC for a constant offset, choose an optional signal to add to Amount, then select Output. Unpatched attenuator 1 sums into 2 until its output is used by a destination or a trigger. A later Pitch connection interrupts the cascade from lower-numbered oscillators. Feedback 2 separates the right side from the front-panel modulation. Time 1 and Time 2 bend independently by up to 300 ms within the delay range.

Choose Filter end under Filter trigger for an attack/release loop. Amp end under Amp trigger can sustain a repeating sound without holding a key. Choose Keyboard to return to normal playing. Silent releases that envelope. External L/R take normalized host signals above 0.2975 as high. These are software control inputs.

The Dusk comparison repeats four bars at 7.5 seconds. The second pass loops the filter envelope and routes it to Cutoff 1 and VCA 2, with inverted Aux LFO on Cutoff 2. Both use the same MIDI and leave the FX rack off. Rebuild with PluginCheck modes `atlanta` and `cv`, then `.venv/bin/python cv_compare.py`.

[Blind 808 test](build/Bentriarch-808-ABX.html) · [Blind bell test](build/Bentriarch-Glass-ABX.html)

Open either HTML file offline. Listen to all three clips and identify the reference that matches X. Each of the 12 trials randomizes both the reference order and X. These are software-only tests. An automated browser check played through all trials muted at accelerated speed with known answers to validate scoring. No human listening result has been collected.

For a future hardware test, capture the same MIDI and panel settings on both instruments, bypass production effects, align the first onset and trim both to the same length. Keep performance differences within the passage intact. Use stereo WAVs at 48 kHz with headroom. Run `.venv/bin/python blind_test.py reference.wav candidate.wav build/comparison.html`. The page embeds both level-matched clips and runs offline. Keep unnormalized originals for calibration.

[Rack listening test](build/Rack-AB.wav) · [Measurements](evidence/rack.txt) · [FX panel](build/FX.png) · [I/O panel](build/I_O.png)

The main stereo FX rack defaults to bypass. Weight combines the octave divider, low drive and compression. Bite adds high drive and clipping. Motion FX combines chorus and width. Bloom combines reverb and width. These fixed macros add to the individual knobs up to their limits. Double-click to reset. The octave divider works best with isolated bass notes. Chords can cause uneven tracking. The stereo-linked compressor has a fixed threshold. The bell EQ controls frequency, gain and Q. The clipper precedes trim. Check the output meter when boosting.

I/O can replace the noise, filter, VCA and delay feeds independently. Silent interrupts a connection. Delay inputs change the send and preserve the dry path. Direct oscillator or external feeds into delay can sound with no key held. The mixer bus carries the same mono signal on both channels. Filter and mixer taps are pre-VCA and bypass FX.

To regenerate the comparison, run PluginCheck against the same VST3 with each of the arguments `atlanta` and `rack`, then run `.venv/bin/python rack_compare.py` with FFmpeg on PATH. Both clips use the same MIDI. Integrated loudness is matched per phrase with constant gain. The 808 switches at 3.75 seconds and Glass at 11.25 seconds.

[After Hours](build/atlanta/After%20Hours.wav) · [Eight bars](build/atlanta/Eight%20bars.wav) · [Stems, MIDI and settings](build/After-Hours-128.zip)

After Hours is an original 128 BPM instrumental in F-sharp minor. The beat enters at 3.75 seconds. Rebuild with PluginCheck and the extra argument `atlanta`, then `.venv/bin/python atlanta_mix.py`. The test uses the loaded VST3 for all four pitched tracks and synthesizes the percussion separately.

- **Mod** controls the main and auxiliary LFOs. Wheel min auditions modulation without hardware. Staircase samples the main triangle at the Arp clock. Velocity and channel pressure each drive a signed destination. Expression starts at zero. Ember scales the auxiliary rate and adds to the cutoff and width amounts.
- **Arp** follows held keys. Hold latches a chord until you release all keys and play a replacement. With Run off, Hold sustains the keyboard. Tap at least twice to set tempo. Host restores DAW sync. Swing ranges from 22% to 78% with 50% straight. Repeat ends controls whether Forward / back plays each turning point twice. New steps save the last key velocity of each chord. Run enables playback. Choose a sequence slot, press Record and release each chord to append it. Set Ratchet before entering a chord. Rest and Tie append steps. Back removes the final step after recording stops. The arrows page through eight steps. Stop recording and choose the keyboard mode. Closing the page disarms recording. Keyed playback starts with the first note. The internal clock uses host tempo with a 120 BPM fallback, tapped tempo or a free rate.
- **Audio** routes oscillators or external stereo input to mixer channels and linear FM or width modulation. FM is a signed frequency offset with a positive lower frequency limit. The preceding oversample supplies feedback. Gain depth blends the selected control with unity, with negative polarity available. Optional extra stereo buses carry envelope-gated oscillator pairs and delay taps. Host support is required.
- **Flow** adds Wide filter for 20 Hz to 20 kHz and low-pass self-oscillation at high resonance. Start with low volume. Stack all preserves old patches. Reset restarts rotation after all keys lift, Rotate continues it, First free uses the lowest free slot and recall variants restore stolen held notes.

[Native sequencer](build/Sequence.png) · [Modulation](build/Mod.png) · [Audio routing](build/Audio.png)

[Night Shift trap mix](build/trap/Night%20Shift.wav) · [Stems, MIDI and settings](build/Bentriarch-Trap.zip) · [Sync comparison](build/trap/Sync%20comparison.wav)

In **Sound**, turn on Sync Enable and select 1 → 2, 2 → 3 or 3 → 4. Each selected oscillator restarts from the preceding oscillator's edge. Bypass retains the link choices. In the comparison the second oscillator runs at 4 ft and +480 cents. The first take runs free and the second starts at 3.58 s with sync enabled. Both use the same phrase and matched RMS.

To regenerate the 144 BPM F minor test, run the PluginCheck command below with the extra argument `trap`, then `.venv/bin/python trap_mix.py`. The loaded VST3 renders the 808, Glass and Dusk parts. Python synthesizes the percussion and mixes the stems. The MIDI and text recipes are for separate VST3 instances. The 808 test compares 127- and 512-frame renders exactly.

[Hear Flow](build/Bentriarch-12.wav) · [VST3 editor](build/Flow.png)

Open **Flow** in the VST3 to select series, parallel or stereo filters. Independent unlocks Res 2. Split applies the filter contour to the left and amp contour to the right. Drone holds both channels open until you change mode. Legato glide only slides connected notes. Select 10 s envelopes to extend both sets of time controls above one second. The original automation range remains the default.

Select a right clock division in Flow to reveal the clock source and left division. Host follows DAW tempo. Arp / Tap shares the Arp tempo override or follows its host fallback. In free-rate Arp mode, four steps count as one beat. Input L and Input R use rising edges on the optional stereo input bus, one pulse per quarter. A normalized value above 0.36 triggers after the input drops below 0.18. If no valid pulse pair arrives or pulses stop for four seconds, the free settings apply. Use an isolated clock channel and leave instrument gain at zero to avoid mixing pulses into the sound.

Spacing adds a millisecond offset to the right time. A left division replaces that offset. Host and free times retain the 35–780 ms range. Arp / Tap and external pulses extend the upper bound to three seconds. The readout shows target times before CV and Motion. CV ms keeps the original 300 ms depth. CV ±33% scales each time and CV steps moves through up to five divisions either way. Follow Ember preserves the original feedback behavior. Stereo and Ping pong override it.

Reproduce the 15 s listening example with the PluginCheck command below followed by `demo`. The same 120 BPM phrase plays dry, with performance changes at 5 s, and with tempo-synced ping pong at 10 s. To repeat the cross-version test use the current PluginCheck with the old 0.11 bundle and `export11`, then the new bundle and `compare`.

Open **Sound** in the VST3 for individual waveform, octave range, cents and mixer level on each oscillator. Global follows the main wave menu. The filter and amplitude envelopes each have four stages. Raise filter Amount from zero to hear the filter contour. Ember adds its own contour and oscillator offsets. Edits to these controls are host parameters.

Open **Patch** in the VST3 or full standalone, or **Studio** in the legacy preview. Drag a top plug to a lower jack or click the two in turn. New routes start at 25%. Drag a cable vertically for depth, hold Shift for fine adjustment or type a percentage. Negative routes carry a minus mark. Zero disconnects. Undo and Redo cover up to 128 cable edits in this editor session. Preset changes clear standalone history. The six sources and twelve destinations provide 72 control routes. Ember's built-in modulation is separate. The VST3 and full standalone both include the Sound page.

## Play on Mac

The full standalone instrument uses the same editor and processor as the VST3. It opens on Panel. Use the standalone Options menu to configure audio and MIDI.

    cmake --build build --config Release --target BentriarchSynth_Standalone -j 6
    open build/BentriarchSynth_artefacts/Release/Standalone/Bentriarch.app

### Legacy eight-knob preview

    cmake --build build --config Release --target BentriarchApp -j 6
    open build/BentriarchApp_artefacts/Release/Bentriarch.app

Use the on-screen keyboard or click it to focus and play A S D F G H J K plus W E T Y U. Connect an external MIDI keyboard before launch and select its input from the top menu. Choose Initial saw or Tidal, then adjust waveform, mono/duo/four-note mode and the eight knobs. Save copy writes a new .bent file under ~/Library/Bentriarch/Presets. Changing presets or saving restarts the audio engine and cuts tails. The meter shows the larger channel peak. The live knob display uses MIDI-scaled values and does not mirror external CC edits in real time.

[Keyboard callback test](evidence/play.txt) and [sample-accurate preset recall tests](evidence/recall.txt). The separate VST3 target has passed local host checks. FL Studio validation remains open. MIDI velocity currently gates notes at fixed gain. CC64 controls sustain. In the standalone keyboard bridge, CC80 selects mono, duo or four-note priority in three equal bands and CC81 selects saw, square, triangle, sine or pulse in five bands. Pitch and modulation wheels are performance inputs. The paraphonic voices share envelopes and filters.

## Sound Lab command line

Add --voices 1, 2 or 4 and --save NEW_FILE to capture instrument settings on exit. Load with --live --preset FILE or --preview --preset FILE. An optional --patch FILE overrides the matrix. The versioned preset stores editable settings and routes, excluding active notes, pedal, bend, wheel, modulation phases and delay history. Existing files are never overwritten by --save.

Standalone ARM64 command-line instrument test bench. Run from this folder. The preview plays a quiet two-note phrase on the default output for two seconds. No microphone input. Live MIDI is available separately below.

    ./build/SoundLab_artefacts/Release/SoundLab --preview
    ./build/SoundLab_artefacts/Release/SoundLab --render
    python3 blind.py

## Rebuild on Apple Silicon

Tested on Apple M5, macOS 27.3 (26C60), Xcode 27.2 (27B52), CMake 4.4.5, Python 3.10.20. FL Studio was absent from Applications and Spotlight results. From a fresh checkout with Xcode selected, CMake and uv on PATH, run

    git clone --no-checkout https://github.com/juce-framework/JUCE.git vendor/JUCE
    git -C vendor/JUCE checkout 70ab2dbca5af5768dea1c1c2de71cff9f74e7c85
    uv venv --python 3.10
    uv pip install numpy==2.2.6 matplotlib==3.10.9
    cmake -S . -B build -G Xcode
    bash run.sh

Open build/Bentriarch.xcodeproj for debugging. run.sh rebuilds Release, replaces generated evidence, renders twice, checks WAV hashes, plays the device test and runs analysis. WAVs and raw probes stay local. Repeat hashes test the same binary and machine. CPU timings vary. See [build](evidence/build.log), [device](evidence/device.log), [repeat](evidence/repeat.log), [results](evidence/results.csv), [plots](evidence/report.png), [transients](evidence/transients.txt) and [sources and recording protocol](docs/REFERENCE.md).

## Experiment 01 · filter selection

All three use original four-pole trapezoidal low-pass stages. Model 0 saturates the input before linear feedback. Model 1 solves saturation inside the feedback loop. Model 2 also compresses between stages. Fixed iteration bounds and feedback below the linear oscillation threshold limit runaway. Each test starts with fresh state. The isolated filter bench varies low-pass oversampling independently of the oscillator and mixer.

48 kHz measurements at 4×, one filter, one timed sweep. Core fraction is elapsed processing time divided by signal duration, excluding WAV writes. These are indicative costs, not real-time scheduling guarantees.

| Model | Nonharmonic residual | ns/sample | One core | Listen |
|---|---:|---:|---:|---|
| 0 | −73.92 dBc | 77.4 | 0.37% | [sweep](evidence/48000_0_4.wav) |
| 1 | −70.77 dBc | 94.0 | 0.45% | [sweep](evidence/48000_1_4.wav) |
| 2 | −70.46 dBc | 232.0 | 1.11% | [sweep](evidence/48000_2_4.wav) |

**Provisional choice is model 1 at 4×.** It permits drive-dependent feedback compression at less than half model 2's cost. Model 0 wins on speed and measured residual at 48 kHz. Retain it as the baseline. Model 1 measured −22.34 and −39.17 dBc at 1× and 2× respectively.

- All 27 combinations of rate (44.1/48/96 kHz), model and factor (1/2/4×) passed finite-output and decay checks. Sweep a 173 Hz sine at 0.25 then 6 peak, each second ramping pole cutoff exponentially from 60 Hz to 18 kHz and resonance from zero to full. Last 100 ms after one second of silence must peak below 0.001. See render.cpp for exact inputs.
- Aliasing proxy uses one coherent second of 7013 Hz sine at peak 4 after 250 ms warmup, 15 kHz cutoff and 0.2 resonance. Sum FFT power outside DC and exact harmonic bins relative to fundamental. All nine 4× cases beat the internal −60 dBc screening threshold. This includes numerical error and cannot isolate every foldback or characterize oscillator and mixer aliasing. Response probe uses a 0.001 impulse at 2 kHz cutoff and 0.5 resonance.
- All 69 stereo PCM16 WAVs repeated byte-for-byte and matched 0.080 RMS within 0.0001. RMS matching approximates perceived loudness. 48 kHz device callback produced 55,834 non-silent frames. No acoustic loopback or subjective listening result. blind.py randomizes the three 48 kHz 4× sweeps and records listener notes before revealing model identities.

## Experiment 02 · shared articulation

Model 1 at 4×, MIDI 57 held one second, one second release window. [Saw](evidence/48000_saw.wav), square, pulse, triangle and sine use one oscillator, 16 kHz cutoff. [Beating](evidence/48000_beat.wav) spreads four saws over ±3 cents. Drive raises mixer gain to 7. Noise adds seeded hiss and pitch wander. [Envelope](evidence/48000_envelope.wav) sweeps from 400 Hz with four octaves of contour. [Chord](evidence/48000_chord.wav) adds 60, 63 and 66 at 200 ms intervals. Series and parallel use the PM0.6 four-pole high-pass. Stereo uses offset low-passes. [Delay](evidence/48000_delay.wav) uses 235/312 ms modulated fractional taps, 45% feedback and 55% additive wet level. Stereo correlation measured 0.824. No validated BBD clock, bandwidth, companding or noise model.

The render thread owns the fixed note stack and DSP state. Delay storage is allocated before processing. Gain, pitch, waveform weights and filter controls slew. Change model and oversampling only between runs. Live filter routing uses a 6 ms crossfade. Device output and deterministic generation passed. Physical keyboard testing, subjective click checks, host integration and hardware comparison remain open. Obtain isolated direct captures and repeat blinded comparisons before accepting fidelity. See the 0.14 section above for the current VST3.

## PM0.2 · Play the lab from MIDI

    bin=build/SoundLab_artefacts/Release/SoundLab
    "$bin" --inputs
    "$bin" --live

Choose **Bentriarch Sound Lab** as a MIDI destination in a local sequencer, then press Return in Terminal to close the input. For a connected keyboard use `"$bin" --live 0` with the index from --inputs. Start at a low monitoring level. The instrument uses the default stereo output and combines channels into one paraphonic keyboard. Velocity zero releases the note. Other velocities use the same gain. Bend spans ±2 semitones. CC74 controls cutoff, CC71 resonance and CC91 delay mix. CC120 and CC123 release held notes with the envelope. Timing is block-boundary, with sustain support and no sample-offset scheduling yet.

Run `"$bin" --midi-test` to exercise CC and bend mapping, forced queue overflow, note recovery and a separate sender process addressing a unique virtual CoreMIDI destination. [Latest run](evidence/midi.txt). The 256-event queue drops on contention or overflow and schedules all notes for release. The device test checks event count, audio activity and silence after release. No physical input was listed on this Mac.

## Reference intake · isolated A3

Follow the [capture protocol](docs/REFERENCE.md). Use a one-second MIDI 57 gate, at least 500 ms of release, no other sounds, stereo PCM16 or PCM24 at the same rate as the candidate. Choose a matching waveform. Record any control mismatches, including filter cutoff, sustain and gain. The existing waveform patches are starting points.

    .venv/bin/python compare.py /path/to/capture.wav evidence/96000_saw.wav > build/comparison.json
    .venv/bin/python test_compare.py

The report identifies inputs by SHA-256, finds the first 5% peak crossing in either channel, keeps interchannel alignment, and normalizes 1.5 seconds by shared stereo RMS. It reports the candidate gain adjustment, 10 ms envelope bins, L/R correlation and 16 harmonic bands from the middle half-second. The fundamental search assumes A3 (160–280 Hz, 2 Hz bins). Check for leading noise or transient spikes before interpreting. No automatic resampling, perceptual score or hardware verdict. [Synthetic regression](evidence/comparison-test.txt) uses a known offset and half-gain PCM24 copy of the rendered saw.

## PM0.3 · Source aliasing and tuning

[Full measurements](evidence/source.csv) · [Engine timing](evidence/source_cpu.csv) · [Capture tests](evidence/capture-test.txt)

The engine now oversamples oscillators and tanh mixing together at 4×, then decimates before filtering. The seeded noise sample is held across substeps. Saw, square and quarter-duty pulse crossfade from PolyBLEP to a finite Fourier sum between 2.5% and 3.5% of sample rate. Partials fade from 45% to 49% of sample rate. Triangle retains its slope correction because replacing it increased driven residual in early tests. Spacing now offsets filter 1. Bend adds to the existing tuning. The low-pass suite retained all 27 original WAV hashes. Source and spacing changes intentionally revised all 42 synth renders.

The probe measures MIDI 105 (3520 Hz), one oscillator, 16 kHz cutoff, centered spacing, model 1 at 4×, 250 ms warm-up and a one-second Hann window. The left output residual excludes DC and ±3 Hz around harmonics. It includes numerical noise and misses foldback coincident with harmonics. The 48 kHz drive 7 results are in dBc relative to the fundamental.

| Wave | Original source | 4× only | 4× with harmonic taper |
|---|---:|---:|---:|
| Saw | −23.21 | −35.80 | −48.73 |
| Square | −21.44 | −34.40 | −44.85 |
| Pulse | −20.56 | −33.23 | −46.45 |

These three waves passed the internal thresholds of −55 dBc at drive 1 and −43 dBc at drive 7 at all three rates, with at least 15 dB improvement over base rate. The full tick loop averaged 2.21% of one core at 48 kHz versus 1.61% for the original source in this single-active-oscillator benchmark. These limits apply to this test tone only. Test chord intermodulation and pitch sweeps separately.

## Matched dry capture

Run `bash run.sh` to regenerate [the MIDI clip](build/capture/three-A3.mid) and the stereo PCM24 candidates in build/capture. Keep captures outside Git. Follow [the intake protocol](docs/REFERENCE.md) and use 120 BPM with no swing, quantization or processing. MIDI 57 at velocity 100 starts at seconds 1, 4 and 7, each held for one second. Export the whole ten seconds from clip start. Capture each of saw, square, triangle and pulse separately. Use one 8′ oscillator, dry output, fully open stereo filters, minimum resonance, centered spacing and envelope amount, no tracking or modulation, minimum amp attack and release, full sustain. Document mixer level and interface gain. Model drive 1 is provisional. The clip repeats within one take, so independent passes remain useful.

    .venv/bin/python capture.py /path/to/dry-saw.wav saw > build/dry-saw.json

The tool pairs native rates, checks timing and returns three sets of metrics for each input. Retain the gain readings when evaluating saturation. Measured pulse length uses a 5% peak threshold. Leading noise or a long release can invalidate detection. The generated files are software controls only. Actual hardware captures and listener judgments are still pending.

## PM0.4 · Hardware access unavailable

[Secondary oscillator measurements and limitations](docs/REFERENCE.md#pm04--secondary-shape-comparison). Compare [standard pulse](build/capture/pulse-48000.wav) and [experimental narrow pulse](build/capture/narrow-48000.wav). The software generates both mathematically. The original narrow variant failed the high-drive aliasing target. See PM0.5 below for the revised version. All 69 standard WAV hashes remained unchanged.

## PM0.5 · Narrow pulse audition

    ./build/SoundLab_artefacts/Release/SoundLab --narrow

Use the same virtual MIDI destination or append an input index as for --live. This opt-in patch uses 15.5% duty. The standard preview and live saw are unchanged. [Listen to A3](build/capture/narrow-48000.wav).

With the linear source the largest stray tones were below −100 dBc at 48 kHz. After tanh mixing the seventh harmonic of 3520 Hz folded to 23360 Hz at about −20.5 dBc before the filters. A 95-tap Blackman-windowed sinc at the final 2:1 source decimator sets a corner of 0.39 times the output sample rate. It trades some top octave bandwidth and latency for suppression of mixer products. Narrow duties below 20% also crossfade to the harmonic generator from 1.25% to 1.75% of output sample rate to cover the 96 kHz low end of the sweep. This is a software anti-aliasing choice with no hardware equivalence implied.

[54 stress checks](evidence/narrow.txt) use the PM0.3 residual measurement with drive 1 and 7 at nine pitches and three rates. All passed −55 and −43 dBc respectively. At 48 kHz and drive 7 the A7 result improved from −36.73 to −48.46 dBc. [CoreMIDI test](evidence/narrow-midi.txt) uses the same 13 events as the normal loopback. This sweep tests one oscillator. Intermodulation in chords and subjective brightness remain open.

[UI library research and Apple Silicon compile checks](docs/UI-LIBRARIES.md). Bentriarch retains the original PolyMatrix folder and cache locations for compatibility.

## Four-note mixer stress test

[Chord residuals](evidence/chords.csv) and [single-core timings](evidence/chord_cpu.csv) cover 72 runs. Four oscillator frequencies are 37 Hz times 11, 14, 17 and 21, then all four are quadrupled for the higher chord. Both pulse widths use drive 1 and 7, no detune, 16 kHz cutoff, zero spacing and model 1 with fixed 4× ladder processing. Only the oscillator and mixer rates vary. The test releases the inner and outer notes out of order and checks for silence.

The tones and their ordinary intermodulation products all fall on the same frequency grid. After a quarter-second settling period, a one-second Hann FFT compares energy outside ±3 Hz of that grid with on-grid energy, excluding DC. This captures many aliases without treating ordinary difference tones as errors. Leakage can contribute and aliases landing on the grid are missed. This ratio uses a different denominator than the single-note test. Regression checks require finite output, peak below unity and at least 10 dB improvement over base rate in both oversampled versions.

At 48 kHz with the lower chord, 15.5% pulse and drive 7, residuals were −25.93, −41.59 and −47.83 dB at 1×, 4× and 8×. Respective engine times were 2.38%, 4.87% and 7.81% of one M5 core. These are single timed runs, excluding file I/O. Keep playback at 4×. The 8× experiment helps heavily driven chords but adds cost and provides negligible benefit on several low-drive cases. Set sourceFactor before the first tick only.

## PM0.6 · Dual filter lab

Choose a route at launch. Each accepts an optional MIDI input index and otherwise creates the Bentriarch Sound Lab destination.

| Command | Signal path | 48 kHz example |
|---|---|---|
| `--live` | LP1 left, LP2 right | [Stereo](evidence/48000_stereo.wav) |
| `--series` | HP1 into LP2, mono | [Series](evidence/48000_series.wav) |
| `--parallel` | HP1 and LP2 averaged, mono | [Parallel](evidence/48000_parallel.wav) |

CC74 adjusts the common cutoff. CC16 offsets filter 1 by ±3 octaves with center at 64. CC71 controls resonance for both filters until CC17 selects a separate filter 2 resonance (1–127). Send CC17 zero to link them again. CC18 sets tracking from off to one octave per octave. The newest held note sets the offset, with MIDI 57 as the pivot. Release restores the preceding held key or holds the last offset through the release tail. Controller assignments and pivot are lab choices.

The new high-pass reverses the four-pole low-pass spectrum by complementing the pole coefficient and negating each unit delay. Both parallel branches now have equal FIR latency. Series runs through both filters and incurs both delays. This is a DSP experiment. No hardware recording established the actual high-pass topology or transfer curve.

[High-pass data](evidence/highpass.csv) cover three models, three rates and three oversampling factors. At 48 kHz, model 1, 4× and zero resonance, a 2 kHz pole setting measured −49.23 dB at 500 Hz, −12.04 dB at 2 kHz and −1.05 dB at 8 kHz. The stress input was a 1501 Hz sine at 8 peak with a one-second 20 Hz to 18 kHz sweep at full resonance, followed by one second of silence at 2 kHz cutoff. [Routing checks](evidence/routing.txt) exercise tracking, resonance isolation, full-range spacing sweeps, overlapping notes and release. The [series](evidence/series-midi.txt) and [parallel](evidence/parallel-midi.txt) loopbacks use the same 13-event CoreMIDI phrase as stereo. CC16–18 are checked in the separate queue test.

## PM0.7 · Articulation and stereo echo

[Listen to the same phrase twice](build/Bentriarch-07.wav). The first eight seconds use linear envelopes and dry output. The second pass uses curved envelopes and 250/375 ms modulated cross-feedback. Both share a single gain adjustment. This illustrates their combined effect. The individual [envelope](evidence/48000_envelope.wav) and [delay](evidence/48000_delay.wav) renders isolate each change.

Live and preview modes now use normalized exponential curves with exact sample endpoints. The attack, decay and release exponents are 2, 4 and 5. Retrigger starts at the current amplitude. Linear segments remain available for the baseline fixtures. Set curve mode before playing. The changes to the standard WAVs are confined to the envelope and delay fixtures at three rates.

| MIDI CC | Lab control |
|---|---|
| 73 / 72 | Amp attack / release, 2 ms to 10 s, applied at next stage start |
| 23 | Multi-trigger at 64 and above |
| 24 | Filter envelope depth in octaves, center 64, 16 steps per octave |
| 91 | Additive wet level |
| 19 / 20 | Right delay time 35–780 ms and left offset in 5 ms steps around 64 |
| 21 / 22 | Feedback up to 92% and cross-feedback at 64 and above |

The delay slews both read heads and limits the feedback signal with tanh. Two low-pass stages darken each repeat. Their frequency is 1,500,000 divided by delay in milliseconds, limited to 1.9–10 kHz. This is an experimental voicing rule. Hardware clocking, noise and companding remain unverified.

[Articulation tests](evidence/articulation.txt) include attack interruption, release, legato, retrigger, impulse timing, alternating channels and feedback decay. At 48 kHz and 312 ms the first echo arrived at frame 14,976. Relative to DC, 8 kHz fell by 10.74 dB on each successive repeat. The test also exercises large time changes and feedback limits. Run the memory checks with

    clang++ -std=c++20 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer articulation_test.cpp -o build/articulation-san
    build/articulation-san

## PM0.8 · Modulation wheel and auxiliary LFO

[Listen to the 12-second comparison](build/Bentriarch-08.wav). Each three-second section uses the same single narrow pulse oscillator, MIDI 52 and fixed output gain. The sections are dry, vibrato, pulse-width modulation and triangle filter sweep. A single oscillator keeps detuned beating out of the measurement. [Audio checks](evidence/demo08.txt) estimate the strongest fundamental bin, sixth harmonic and treble ratio across 100 ms windows. Changes in spectral balance can shift the peak bin without changing oscillator tuning.

Start `./build/SoundLab_artefacts/Release/SoundLab --narrow` for pulse-width control. The default saw supports pitch and filter modulation. Send CC1 to hear the main sine LFO. Its default pitch depth is 35 cents at 5 Hz. For PWM alone, send CC26 zero, CC28 full and CC1 full. The auxiliary triangle runs independently of the wheel.

| MIDI CC | Lab assignment |
|---|---|
| 1 | Main depth from zero to full |
| 25 / 30 | Main / auxiliary rate, 0.07–20 Hz logarithmic |
| 26 | Main pitch depth, 0–200 cents |
| 27 / 31 | Main / auxiliary filter depth, 0–4 octaves |
| 28 | Pulse-width excursion up to ±9 percentage points |
| 29 | Pitch targets all (0–42), odd (43–84) or even (85–127) oscillators |

[Modulation measurements](evidence/modulation.txt) use a 3520 Hz pulse at 15.5% nominal duty, 4 Hz modulation, three excursion depths and two drive settings at three sample rates. The FFT excludes ±80 Hz around DC and each harmonic to allow for intended sidebands. This is an off-band residual check. It can miss in-band aliases or count wide sidebands as residuals. The checks require less than −55 dBc at drive 1 or −43 dBc at drive 7 and less than 0.5 dB RMS change from zero excursion. The wheel-off regression compares all 69 baseline WAVs. Audio-rate modulation, graphical patching and hardware verification remain open.

## PM0.9 · Modulation matrix

[Listen to Tidal](build/Bentriarch-09.wav). The same phrase plays for seven seconds with no cables and seven seconds with [nine connections](patches/tidal.matrix). Both passes use the narrow pulse, the same wheel ramp and one common output gain.

    bin=build/SoundLab_artefacts/Release/SoundLab
    "$bin" --narrow --patch patches/tidal.matrix

Append `--patch FILE` after an optional input index in any live mode. Press Return to print the active routes. To save live edits, redirect standard output to a **new** file, for example `"$bin" --narrow --patch patches/tidal.matrix > build/my-tidal.matrix`. The shell truncates the output before launch, so always choose a different file from the input. Only routing is saved. Use the same launch mode and controller settings when comparing patches.

Each line contains a source, destination and signed depth from −1 to 1. Lines may contain # comments. Negative values invert the source. A depth of zero disconnects the route. Last entry wins for duplicates. An invalid name, value or extra field rejects the file before audio starts.

| Source index | Name and signal |
|---|---|
| 0 / 1 | sine / triangle, bipolar free-running LFOs before wheel scaling |
| 2 / 3 | filter_env / amp_env, unipolar ADSR outputs |
| 4 / 5 | wheel / bend, unipolar mod wheel and bipolar pitch bend |

| Destination index | Name and full-depth change |
|---|---|
| 0–3 | pitch1 through pitch4, 200 cents each |
| 4 | width, 9 percentage points on pulse |
| 5 | drive, three octaves of gain |
| 6 / 7 | cutoff / spacing, four octaves common or three octaves on filter 1 |
| 8 / 9 | res1 / res2, one normalized unit each |
| 10 / 11 | wet / feedback, one normalized unit each, feedback limited to ±0.92 |

Send CC102 with the source index, CC103 with the destination index and CC104 with the signed depth (0 inverted, 64 disconnected, 127 full positive). CC105 at 127 clears all routes. The instrument combines channels and uses one shared selection. Existing wheel and pitch-bend behavior remains active. Destination sums are limited to ±1 and smoothed with a 4 ms time constant. The matrix runs on the audio thread with fixed storage. File parsing and printing run outside the callback.

[Tests](evidence/matrix.txt) cover all 72 inverted connections in isolation, smoothing, disconnects, invalid files, serialization and a three-rate stress sweep with all routes at both extremes. The live loopback sets triangle to spacing at −0.5 and verifies the stored depth. Version 0.11 adds graphical control routing. The Audio tab adds oscillator and mixer routing in 0.14.

## Bentriarch VST3 · 0.10.0

The VST3 is a separate stereo instrument with an on-screen keyboard, eight rotary controls, waveform, voice mode and Ember. The host persists these eleven parameters. Incoming note events are applied at their sample offsets. Control automation updates once per block. Host MIDI accepts pitch bend, wheel, sustain and note release commands. Link hardware knobs to plugin parameters through your host. Note velocity currently gates a fixed level. The standalone patch matrix, full .bent file loader and standalone preset browser are not exposed in this first plugin.

[Listen to the comparison](build/Bentriarch-10.wav). The first eight seconds are the initial four-oscillator saw, followed by the same phrase RMS matched with [Ember](patches/Ember.bent). To reproduce the second pass in the VST3, select the saw, enable Ember and set cutoff to 620 Hz, resonance to 58%, drive to 2.4 and delay to 34%. Ember adds octave layering, drift, contour, opposite stereo motion and cross-feedback. Both passes are software. No hardware fidelity score is implied.

    cmake --build build --config Release --target BentriarchSynth_VST3 PluginCheck -j 6
    build/PluginCheck_artefacts/Release/PluginCheck build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3

[Installed plugin tests](evidence/installed-plugin.txt) use an independent local JUCE host process. It discovers the bundle, schedules overlapping notes and releases, checks for premature audio, automates cutoff, restores state in fresh instances, compares rendered samples and constructs an editor. Tests cover seven buffer lengths per rate. These results do not demonstrate FL Studio compatibility.

### Apple Silicon test package

    cmake -S . -B build-universal -G Xcode -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
    cmake --build build-universal --config Release --target BentriarchSynth_VST3 -j 6
    bash qa-mac.sh --setup
    bash package-mac.sh

The packaging script selects the ARM64 slice, signs locally, archives the bundle with listening example and [instructions](docs/Mac-test.txt), then extracts it and repeats the host tests. The deployment target is a build setting. Compatibility on older macOS versions remains untested. This development package lacks Developer ID signing and notarization. Confirm applicable JUCE terms before distribution.
