# Bentriarch

**[Get Bentriarch Native on Patches Community](https://patches.sequins.music/items/01a2b8fe-effd-72f5-99dd-fa7cd7ed2073)**

Listen to *Black Iris*, *Low Crossing* and *Frost Lines* on the device page. Add Bentriarch Native to your Patches Library, then load it on a notes track. Hold one note to stack all four oscillators. Add a fifth and a third to split the oscillators across the chord. Turn **Cutoff** and **Contour** to shape the attack.

## Choose a version

| Version | What you get | Availability |
| --- | --- | --- |
| Bentriarch Native v1 | Four oscillators, shared envelope, stereo low-pass filter, glide and echo. The compact controls omit the full patch panel, alternate filter models, arpeggiator and original presets. | [Patches Community](https://patches.sequins.music/items/01a2b8fe-effd-72f5-99dd-fa7cd7ed2073) |
| Bentriarch 0.77 for Mac | Full panel with 74 patch sockets, a 49-key keyboard, selectable filters, arpeggiator and eight starter patches. | C++ source in this repository. The Mac installer is private. |

## Build the full instrument on Apple silicon

Use Xcode, Git and CMake 3.24 or later. From a fresh checkout, fetch the JUCE revision used for this build, then build the standalone application and VST3 plug-in.

```sh
git clone --no-checkout https://github.com/juce-framework/JUCE.git vendor/JUCE
git -C vendor/JUCE checkout 70ab2dbca5af5768dea1c1c2de71cff9f74e7c85
cmake -S . -B build -G Xcode
cmake --build build --config Release --target BentriarchSynth_Standalone BentriarchSynth_VST3
open build/BentriarchSynth_artefacts/Release/Standalone/Bentriarch.app
```

The plug-in builds to `build/BentriarchSynth_artefacts/Release/VST3/Bentriarch.vst3`. To use the full panel in Patches, install the plug-in in a VST3 folder your host scans, rescan and select **Bentriarch** on a notes track.

## Documentation

- [Panel guide](docs/DEVELOPMENT.md#the-panel) covers controls, patch cables and signal routing.
- [Development history](docs/DEVELOPMENT.md) collects listening notes, experiments and reproduction steps.
- [Test results](docs/TESTING.md#panel-control-review) and [coverage notes](docs/PARITY.md) document what has been checked.
- [Reference recordings](docs/REFERENCE.md) describe the recording and comparison process.
