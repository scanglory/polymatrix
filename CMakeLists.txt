cmake_minimum_required(VERSION 3.24)
set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "Target Mac architectures")
project(Bentriarch VERSION 0.77.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
add_subdirectory(vendor/JUCE EXCLUDE_FROM_ALL)
juce_add_console_app(SoundLab PRODUCT_NAME "Bentriarch Sound Lab")
target_sources(SoundLab PRIVATE main.cpp render.cpp)
target_link_libraries(SoundLab PRIVATE juce::juce_audio_devices)
target_compile_definitions(SoundLab PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)

juce_add_gui_app(BentriarchApp PRODUCT_NAME "Bentriarch" BUNDLE_ID "studio.bentriarch.play")
target_sources(BentriarchApp PRIVATE Play.cpp)
target_link_libraries(BentriarchApp PRIVATE juce::juce_audio_utils)
target_compile_definitions(BentriarchApp PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)

juce_add_plugin(BentriarchSynth
    COMPANY_NAME "Bentriarch"
    BUNDLE_ID "studio.bentriarch.instrument"
    PLUGIN_MANUFACTURER_CODE Bntr
    PLUGIN_CODE Bnth
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    VST3_CATEGORIES Instrument Synth
    PRODUCT_NAME "Bentriarch")
juce_add_console_app(PluginCheck PRODUCT_NAME "PluginCheck")
foreach(app IN ITEMS BentriarchSynth PluginCheck)
    target_link_libraries(${app} PRIVATE juce::juce_audio_utils)
    target_compile_definitions(${app} PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
endforeach()
target_sources(BentriarchSynth PRIVATE Plugin.cpp)
target_sources(PluginCheck PRIVATE PluginCheck.cpp Plugin.cpp)
target_compile_definitions(PluginCheck PRIVATE JUCE_PLUGINHOST_VST3=1)

juce_add_binary_data(BentriarchArt NAMESPACE InstrumentArt HEADER_NAME InstrumentArt.h
    SOURCES artwork/Knob.png artwork/KnobShadow.png artwork/Selector.png artwork/Jack.png artwork/Toggle.png artwork/Button.png
    artwork/SliderCap.png artwork/Plug.png artwork/BlackKey.png artwork/PitchWheel.png artwork/Grain.png
    artwork/Barlow.ttf artwork/BebasNeue.ttf artwork/Michroma.ttf)
foreach(app IN ITEMS BentriarchSynth PluginCheck BentriarchApp)
    target_link_libraries(${app} PRIVATE BentriarchArt)
endforeach()
