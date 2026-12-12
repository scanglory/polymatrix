# Bentriarch UI library review · 12 December 2026

**Recommendation.** Build the instrument with native JUCE controls and an original LookAndFeel. Evaluate ff_meters first if the project needs a ready-made stereo meter. Keep the patch surface custom. No extra library is required to start.

The project pins [JUCE 9.0.7 at 70ab2db](https://github.com/juce-framework/JUCE/blob/70ab2dbca5af5768dea1c1c2de71cff9f74e7c85/modules/juce_core/system/juce_StandardHeader.h). Its existing ARM64 console build covers audio. The compile probes below are isolated from the instrument target. [JUCE licensing](https://github.com/juce-framework/JUCE/blob/70ab2dbca5af5768dea1c1c2de71cff9f74e7c85/LICENSE.md) offers AGPLv3 or JUCE commercial terms. Third-party licenses apply separately.

| Need | Best fit | Integration considerations |
|---|---|---|
| Knobs and macros | [Slider](https://docs.juce.com/master/classjuce_1_1Slider.html) with [LookAndFeel_V4](https://docs.juce.com/master/classjuce_1_1LookAndFeel__V4.html) | Override drawRotarySlider. Retain native interaction and accessibility, show units, support typed values and reset. For plugin automation use [SliderAttachment](https://docs.juce.com/master/classjuce_1_1AudioProcessorValueTreeState_1_1SliderAttachment.html). |
| Playable keyboard | [MidiKeyboardComponent](https://docs.juce.com/master/classjuce_1_1MidiKeyboardComponent.html) in juce_audio_utils | Customize black and white key drawing. Route UI notes through the existing bounded MIDI input path. Reflect hardware notes via a separate UI snapshot. Test focus loss and stuck-note recovery. |
| Stereo peak/RMS | [ff_meters at ef3ada0](https://github.com/ffAudio/ff_meters/tree/ef3ada00c358b55c324abd1810eddb3ce639c2f6), [BSD 3-Clause](https://github.com/ffAudio/ff_meters/blob/ef3ada00c358b55c324abd1810eddb3ce639c2f6/LICENSE.md) | Includes customizable LevelMeter and a [source](https://github.com/ffAudio/ff_meters/blob/ef3ada00c358b55c324abd1810eddb3ce639c2f6/LevelMeter/LevelMeterSource.h). Pre-size outside processing. Audit audio/UI access and time calls. For two simple bars, publishing atomic peaks to a UI timer may be easier. |
| Patch sockets and cables | Native Component, Path and hit testing. [AudioPluginHost graph example](https://github.com/juce-framework/JUCE/blob/70ab2dbca5af5768dea1c1c2de71cff9f74e7c85/extras/AudioPluginHost/Source/UI/GraphEditorPanel.cpp#L648-L722) | The example shows Bézier paths and connection hit regions. Keep the modulation routing model independent. Offer source and destination selectors for keyboard operation alongside dragging. |
| Editable panel layouts | [Foleys GUI Magic at d53d998](https://github.com/ffAudio/foleys_gui_magic/tree/d53d998e2bc3fb3ca394f1ee5b0c2f3886a67331), [BSD 3-Clause at this revision](https://github.com/ffAudio/foleys_gui_magic/blob/d53d998e2bc3fb3ca394f1ee5b0c2f3886a67331/LICENSE.md) | Drag-and-drop layout, styling and parameter binding. Worth evaluating for repeatable panels. The patch surface still needs custom behavior. Its [CMake helper](https://github.com/ffAudio/foleys_gui_magic/blob/d53d998e2bc3fb3ca394f1ee5b0c2f3886a67331/CMakeIncludes/Juce.cmake) fetches JUCE without an active version pin. Use the project's checkout for evaluation. |
| Advanced visualizers | [chowdsp_gui and chowdsp_visualizers](https://github.com/Chowdhury-DSP/chowdsp_utils/tree/e97b826ef3de0b0fd92b15cb2e286076f678d8b9#gui-modules) | Both listed GPLv3. [Alternative licensing inquiry](https://github.com/Chowdhury-DSP/chowdsp_utils/blob/e97b826ef3de0b0fd92b15cb2e286076f678d8b9/LICENSE.md) available. Defer for a planned proprietary build. |

## Evaluation before adoption

- Build a small ARM64 Release target against this exact JUCE revision. Verify resize and Retina rendering, repeated editor lifecycle, idle CPU and memory, and no audio-thread allocations or locks. Runtime integration remains unverified.
- Use [JUCE accessibility handlers](https://docs.juce.com/master/classjuce_1_1AccessibilityHandler.html). Check VoiceOver names, values and units, visible keyboard focus, note entry, routing without drag, and clipping indicators independent of color. Native painting alone does not guarantee accessibility.
- Preserve required notices. When host testing is available, verify automation gestures, focus handling and recall in FL Studio.

## Local compatibility checks

On the M5 with JUCE 9.0.7 and Apple Clang, native API declarations passed a C++20 syntax check. Both ff_meters and Foleys GUI Magic independently compiled to Mach-O ARM64 objects with no compiler diagnostics. No application linked or rendered either library. The instrument has no new runtime dependencies.

To reproduce with the linked revisions checked out under vendor, run from the project directory with build present.

    flags=(-arch arm64 -std=c++20 -DNDEBUG -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 -Ivendor/JUCE/modules)
    clang++ "${flags[@]}" -fsyntax-only docs/verify-juce.cpp
    clang++ "${flags[@]}" -Ivendor -c vendor/ff_meters/ff_meters.cpp -o build/ff_meters.o
    clang++ "${flags[@]}" -Ivendor/foleys_gui_magic/modules -c vendor/foleys_gui_magic/modules/foleys_gui_magic/foleys_gui_magic.cpp -o build/gui_magic.o
    file build/ff_meters.o build/gui_magic.o
