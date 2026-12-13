# Bentriarch 0.59 · First FL Studio session

Use a new project on an Apple Silicon Mac. The [Mac guide](Mac-test.txt) includes installation and detailed tests. The development build is ad hoc signed. If macOS blocks it, leave security settings intact and capture the message.

Record the Mac model, macOS version, FL Studio version, sample rate, buffer size and Juno model and connection. Mark each row Pass, Fail or Untested. The first four checks work without a controller.

| Check | What to try | Expected result | Result |
|---|---|---|---|
| Scan | Verify the plug-in and add it to a blank project | The instrument opens and produces stereo audio | |
| Playback | At 128 BPM, import Cinder.mid and load Cinder A in a fresh instance | Two bars of 808 play with the rack off | |
| Automation | Enable Morph mixer. Automate Tone A to B from 0 to 100% in bar one and hold through bar two | The bass changes smoothly, matching the direction of the second pass in Cinder-808.wav | |
| Project recall | Add one modulation cable. Export a WAV. Save a new FLP, quit, reopen it and export again | Cable, both sounds, switch, automation and timing survive. Check for a changed first note, missing release or dropout | |
| Juno notes | Play a chord, overlap notes, then release all keys and the pedal | No stuck notes or doubled attacks | |
| Juno expression | Play soft and hard notes. Test sustain, pitch bend and modulation on a patch with wheel depth | Each supported control responds and returns to rest | |

For a failure, include the row, steps to reproduce and the exact message or a short audio clip. Keep the test FLP and both WAV exports. The comparison WAV is loudness matched, so compare the tone and timing at similar listening levels.
