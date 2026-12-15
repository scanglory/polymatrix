#include <CoreMIDI/CoreMIDI.h>
#include <thread>
#include <CoreFoundation/CoreFoundation.h>
#include <iostream>
#include <juce_audio_utils/juce_audio_utils.h>
#include <stdexcept>
using namespace juce;
void check(bool pass, const char *label) {
  if (!pass)
    throw std::runtime_error(label);
}
#include "ExternalCheck.h"
#include "MixerTapCheck.h"
#include "MixerDCCheck.h"
#include "SlowDelayCheck.h"
#include "WaveCheck.h"
#include "PulseClockCheck.h"
#include "ClockOutCheck.h"
#include "MidiOutCheck.h"
#include "MidiSyncCheck.h"
#include "ProgramCheck.h"
#include "TuningCheck.h"
#include "PanelCheck.h"
#include "TrapCheck.h"
void checkCableMove(bool);
void checkSequenceEditor();
void tuningSeed(AudioPluginFormatManager &, const PluginDescription &);
void sequenceSeeds(AudioPluginFormatManager &, const PluginDescription &);
void checkSoundStrip();
void toneDemo(AudioPluginFormatManager &, const PluginDescription &, bool, bool);
void checkRack();
int main(int argc, char **argv) try {
  ScopedJuceInitialiser_GUI init;
  check(argc == 2 || argc == 3, "Pass the VST3 bundle path");
  {
    std::unique_ptr<AudioProcessor> native(createPluginFilter());
    std::unique_ptr<AudioProcessorEditor> editor(
        native->createEditorIfNeeded());
    int helpCount = 0;
    std::function<void(Component&)> visit = [&](Component& c) {
      if (auto* dial = dynamic_cast<Slider*>(&c)) {
        ++helpCount;
        if (dial->getTooltip().isEmpty())
          throw std::runtime_error("Missing help for " + dial->getTitle().toStdString());
      }
      for (auto* child : c.getChildren()) visit(*child);
    };
    visit(*editor);
    check(helpCount >= 152, "incomplete slider help coverage");
    std::cout << helpCount << " slider controls with help PASS" << std::endl;
    auto snapshotPanel = [&](String prefix) {
      for(auto* child:editor->getChildren())
        if(auto* b=dynamic_cast<TextButton*>(child); b && b->getButtonText()=="Panel") {
          b->setToggleState(true,sendNotificationSync);
          check(editor->getWidth()==1400 && editor->getHeight()==690,"instrument layout");
          auto stream=File::getCurrentWorkingDirectory().getChildFile("build/"+prefix+"Panel.png").createOutputStream();
          check(stream!=nullptr,"panel file");
          stream->setPosition(0);
          stream->truncate();
          check(PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),*stream),"panel snapshot");
          auto retina=[&](String name,Rectangle<int> area) {
            auto shot=editor->createComponentSnapshot(area,true,2.f);
            check(shot.getWidth()==area.getWidth()*2 && shot.getHeight()==area.getHeight()*2,"Retina dimensions");
            auto file=File::getCurrentWorkingDirectory().getChildFile("build/"+prefix+name+".png");
            auto out=file.createOutputStream();
            check(out!=nullptr,"Retina output");
            out->setPosition(0);
            out->truncate();
            check(PNGImageFormat().writeImageToStream(shot,*out),"Retina snapshot");
          };
          retina("Panel-2x",editor->getLocalBounds());
          if (prefix.isEmpty()) {
            retina("Controls-2x",{564,96,575,442});
            retina("Keyboard-2x",{0,535,620,155});
            std::cout<<"Native editor snapshots at 1400x690 and 2800x1380 PASS"<<std::endl;
          }
          b->setToggleState(false,sendNotificationSync);
          return;
        }
      check(false,"missing Panel switch");
    };
    snapshotPanel("");
    int dialCount = 0;
    for (auto* child : editor->getChildren()) {
      auto* knob = dynamic_cast<Slider*>(child);
      if (!knob || !knob->isRotary())
        continue;
      ++dialCount;
      check(child->getWantsKeyboardFocus(), "dial keyboard navigation");
      const auto initial = knob->getValue();
      knob->setValue(knob->getMinimum(), sendNotificationSync);
      auto capture = [&] {
        return child->createComponentSnapshot(child->getLocalBounds(), true, 2.f);
      };
      auto low = capture();
      check(child->keyPressed(KeyPress(KeyPress::upKey)) &&
            knob->getValue() > knob->getMinimum(), "dial keyboard increment");
      check(child->keyPressed(KeyPress(KeyPress::downKey)) &&
            std::abs(knob->getValue()-knob->getMinimum()) < .0001, "dial keyboard decrement");
      knob->setValue(knob->getMaximum(), sendNotificationSync);
      auto high = capture();
      int moved = 0, metal = 0;
      // Exclude the value label. The cap stays illuminated as the index moves.
      for (int y = 0; y < 180; ++y)
        for (int x = 0; x < low.getWidth(); ++x) {
          const Colour a = low.getPixelAt(x,y), b = high.getPixelAt(x,y);
          moved += a != b;
          if (std::abs(x-116)<17 && std::abs(y-90)<17)
            metal += a == b && a.getAlpha()>240 && a.getRed()>110;
        }
      check(moved>100 && metal>850, "painted dial travel and fixed metal cap");
      knob->setValue(initial, sendNotificationSync);
    }
    check(dialCount == 8, "eight main dials");
    std::cout << "Eight rotary controls, arrow steps, fixed caps and 2x index travel PASS" << std::endl;
    auto toggle = [&](String name, String prefix = {}) {
      for (auto *child : editor->getChildren())
        if (auto *button = dynamic_cast<TextButton *>(child);
            button && button->getButtonText() == name) {
          button->setToggleState(true, sendNotificationSync);
          check(editor->getHeight() == 744, "panel expansion");
          auto image =
              editor->createComponentSnapshot(editor->getLocalBounds());
          auto file = File::getCurrentWorkingDirectory().getChildFile(
              "build/" + prefix + name.replaceCharacter('/', '_') + ".png");
          auto stream = file.createOutputStream();
          check(stream != nullptr, "snapshot file");
          stream->setPosition(0);
          stream->truncate();
          check(PNGImageFormat().writeImageToStream(image, *stream),
                "snapshot");
          return;
        }
      check(false, "missing panel");
    };
    toggle("Mix");
    toggle("CV");
    toggle("FX");
    toggle("I/O");
    toggle("Audio");
    toggle("Arp");
    toggle("Mod");
    toggle("Flow");
    toggle("Sound");
    int checked = 0;
    for (auto *param : native->getParameters()) {
      auto *v = dynamic_cast<RangedAudioParameter *>(param);
      if (!v || !v->paramID.startsWith("patch_"))
        continue;
      check(v->convertFrom0to1(v->getValue()) == 0.f, "phantom default cable");
      ++checked;
    }
    check(checked == 72, "patch count");
    toggle("Patch");
    File::getCurrentWorkingDirectory()
        .getChildFile("build/Patch.png")
        .copyFileTo(
            File::getCurrentWorkingDirectory().getChildFile("build/Empty.png"));
    toggle("Sound");
    for (auto *param : native->getParameters()) {
      auto *v = dynamic_cast<RangedAudioParameter *>(param);
      if (!v)
        continue;
      auto id = v->paramID;
      if (id == "patch_0_6" || id == "patch_2_5" || id == "patch_3_10" ||
          id == "patch_4_11" || id == "patch_1_7")
        v->setValueNotifyingHost(id == "patch_1_7" ? .30f : .72f);
    }
    toggle("Patch");
    snapshotPanel("Patched-");
    auto findSwitch = [&]() -> TextButton* {
      for (auto* child : editor->getChildren())
        if (auto* button = dynamic_cast<TextButton*>(child);
            button && button->getButtonText() == "Panel colours")
          return button;
      throw std::runtime_error("missing finish selector");
    };
    MemoryBlock before, after;
    native->getStateInformation(before);
    check(!findSwitch()->getToggleState(), "default graphite");
    findSwitch()->setToggleState(true, sendNotificationSync);
    snapshotPanel("Colour-");
    toggle("Sound", "Colour-");
    auto image = editor->createComponentSnapshot(editor->getLocalBounds());
    check(image.getPixelAt(30, 156).getGreen() > 135 &&
          image.getPixelAt(25, 320).getBlue() > 160, "coloured filter and oscillator panels");
    toggle("Arp", "Colour-");
    toggle("Patch", "Colour-");
    native->getStateInformation(after);
    check(before == after, "finish changed sound state");
    native->editorBeingDeleted(editor.get());
    editor.reset();
    editor.reset(native->createEditorIfNeeded());
    check(findSwitch()->getToggleState(), "finish lost on editor reopen");
    findSwitch()->setToggleState(false, sendNotificationSync);
    check(editor->createComponentSnapshot(editor->getLocalBounds())
              .getPixelAt(22, 175).getGreen() < 65, "graphite restore");
    std::cout << "Panel colours, editor reopen and byte-identical patch state PASS" << std::endl;
    native->editorBeingDeleted(editor.get());
    std::cout << "Native editor expansion and 72 zero-depth defaults PASS"
              << std::endl;
  }
  const bool cableFrames = argc == 3 && String(argv[2]) == "cable-frames";
  checkCableMove(cableFrames);
  if (cableFrames) return 0;
  checkSoundStrip();
  std::cout << std::size(Factory::bank)
            << " factory entries, A/B project recall, held 808 tone sweep "
               "and sequence preservation PASS"
            << std::endl;
  checkSequenceEditor();
  std::cout << "Tap and host tempo, swing timing, endpoint order and recorded "
               "velocity PASS"
            << std::endl;
  checkRack();
  std::cout << "Rack neutral null, octave divider, automation and hot-switch "
               "checks PASS"
            << std::endl;
  std::cout << "12-slot and 256-step recall, four-note recording, rests, ties, "
               "ratchets and transposition PASS"
            << std::endl;
  AudioPluginFormatManager manager;
  auto format = std::make_unique<VST3PluginFormat>();
  OwnedArray<PluginDescription> list;
  format->findAllTypesForFile(list, File::getCurrentWorkingDirectory()
                                        .getChildFile(argv[1])
                                        .getFullPathName());
  check(list.size() == 1 && list[0]->isInstrument, "instrument discovery");
  manager.addFormat(std::move(format));
  std::cout << "Found " << list[0]->name << " " << list[0]->version
            << std::endl;
  if (argc == 3 && String(argv[2]) == "slow-delay") {
    slowDelayCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "sequence-seeds") {
    sequenceSeeds(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "pulse-demo") {
    pulseClockDemo(manager, *list[0],
                   File::getCurrentWorkingDirectory().getChildFile(argv[1]));
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "velocity-seeds") {
    velocitySeeds(manager, *list[0],
                  File::getCurrentWorkingDirectory().getChildFile(argv[1]));
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "clock-beat") {
    midiSyncBeat(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "midi-clock") {
    midiSyncCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "voice-switch") {
    voiceSwitchCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "panel-cc") {
    panelCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "tuning") {
    tuningSeed(manager, *list[0]);
    tuningCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "programs") {
    programCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "midi-out") {
    midiOutCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "clock-out") {
    clockOutCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "pulse-clock") {
    pulseClockCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "waves") {
    waveCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "mixer-dc") {
    mixerDCCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "stack-taps") {
    mixerTapCheck(manager, *list[0], true, true, true);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "curve-taps") {
    mixerTapCheck(manager, *list[0], true, true);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "early-taps") {
    mixerTapCheck(manager, *list[0], true);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "drive-taps") {
    driveTapCheck(manager,*list[0]);
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "mixer-taps") {
    mixerTapCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && (String(argv[2]) == "tone" || String(argv[2]) == "deep-tone" || String(argv[2]) == "mix-tone")) {
    toneDemo(manager, *list[0], String(argv[2]) == "deep-tone", String(argv[2]) == "mix-tone");
    return 0;
  }
  if (argc == 3 && String(argv[2]) == "external") {
    externalCheck(manager, *list[0]);
    return 0;
  }
  if (argc == 3 && (String(argv[2]) == "trap" || String(argv[2]) == "atlanta" ||
                    String(argv[2]) == "rack" || String(argv[2]) == "cv" ||
                    String(argv[2]) == "plain" || String(argv[2]) == "steps" ||
                    String(argv[2]) == "echo" || String(argv[2]) == "alloy" ||
                    String(argv[2]) == "mix" || String(argv[2]) == "anchor" ||
                    String(argv[2]) == "returns")) {
    renderTrap(manager, *list[0], String(argv[2]) != "trap",
               String(argv[2]) == "rack" || String(argv[2]) == "anchor",
               String(argv[2]) == "cv", String(argv[2]) == "mix",
               String(argv[2]) == "echo" || String(argv[2]) == "returns",
               String(argv[2]) == "plain"   ? 1
               : String(argv[2]) == "steps" ? 2
                                            : 0,
               String(argv[2]) == "alloy", String(argv[2]) == "anchor",
               String(argv[2]) == "returns");
    return 0;
  }
  for (int rate : {44100, 48000, 96000}) {
    String err;
    auto create = [&]() {
      auto p = manager.createPluginInstance(*list[0], rate, 512, err);
      if (!p)
        throw std::runtime_error(err.toStdString());
      p->setRateAndBufferSizeDetails(rate, 512);
      p->prepareToPlay(rate, 512);
      return p;
    };
    auto first = create();
    check(first->getTotalNumOutputChannels() == 2 && first->acceptsMidi(),
          "stereo MIDI");
    auto findCut = [](AudioPluginInstance &p) {
      for (auto *x : p.getParameters())
        if (x->getName(64) == "Cutoff")
          return x;
      throw std::runtime_error("Cutoff unavailable");
    };
    auto *cutoff = findCut(*first);
    bool fullChord = false;
    auto play = [&](AudioPluginInstance &p, float velocity = .9f,
                    bool pressure = false, bool wheel = false,
                    bool tail = false) {
      AudioBuffer<float> b(2, 512);
      MidiBuffer midi;
      std::vector<float> signal;
      float peak = 0;
      for (int i = 0; i < rate / 512; ++i) {
        b.clear();
        midi.clear();
        if (i == 0)
          midi.addEvent(MidiMessage::noteOn(1, 52, velocity), 137);
        if (i == 3 && pressure)
          midi.addEvent(MidiMessage::channelPressureChange(1, 105), 53);
        if (i == 0 && wheel)
          midi.addEvent(MidiMessage::controllerEvent(1, 1, 124), 0);
        if (fullChord && (i == 12 || i == 14))
          midi.addEvent(MidiMessage::noteOn(1, i == 12 ? 64 : 67, .9f), 32);
        if (fullChord && (i == 24 || i == 26))
          midi.addEvent(MidiMessage::noteOff(1, i == 24 ? 64 : 67), 32);
        if (i == 10)
          midi.addEvent(MidiMessage::noteOn(1, 59, .9f), 96);
        if (i == 28)
          midi.addEvent(MidiMessage::noteOff(1, 52), 55);
        if (i == 32)
          midi.addEvent(MidiMessage::noteOff(1, 59), 120);
        p.processBlock(b, midi);
        for (int j = 0; j < 512; ++j)
          for (int ch = 0; ch < 2; ++ch) {
            float v = b.getSample(ch, j);
            check(std::isfinite(v) && std::abs(v) < 1, "level");
            if (i == 0 && j < 137)
              check(std::abs(v) < 1e-6, "event offset");
            peak = std::max(peak, std::abs(v));
            signal.push_back(v);
          }
      }
      check(peak > .0005 && (tail || std::abs(signal.back()) < 1e-6),
            "sound and release");
      return signal;
    };
    auto normal = play(*first);
    cutoff->setValueNotifyingHost(.21f);
    MemoryBlock saved;
    first->getStateInformation(saved);
    check(saved.getSize() > 0, "empty state");
    auto second = create();
    second->setStateInformation(saved.getData(), int(saved.getSize()));
    check(std::abs(findCut(*second)->getValue() - .21f) < .002, "state recall");
    auto changed = play(*second);
    check(changed != normal, "automation");
    auto third = create();
    third->setStateInformation(saved.getData(), int(saved.getSize()));
    check(play(*third) == changed, "audio recall");
    auto patched = create();
    auto route = [](AudioPluginInstance &inst) {
      for (auto *v : inst.getParameters())
        if (v->getName(64) == "sine to cutoff")
          return v;
      throw std::runtime_error("missing patch automation");
    };
    route(*patched)->setValueNotifyingHost(.25f);
    MemoryBlock routed;
    patched->getStateInformation(routed);
    auto routedSignal = play(*patched);
    check(routedSignal != normal, "inaudible cable");
    auto reload = create();
    reload->setStateInformation(routed.getData(), int(routed.getSize()));
    check(std::abs(route(*reload)->getValue() - .25f) < .001f &&
              play(*reload) == routedSignal,
          "cable state recall");
    patched->releaseResources();
    reload->releaseResources();
    std::cout << "Signed sine-to-cutoff automation and cable recall PASS"
              << std::endl;
    auto custom = create();
    auto adjust = [&](String name, float normalized) {
      for (auto *x : custom->getParameters())
        if (x->getName(64) == name) {
          x->setValueNotifyingHost(normalized);
          return;
        }
      throw std::runtime_error("missing " + name.toStdString());
    };
    adjust("Osc 2 waveform", .6f);
    adjust("Osc 3 range", .25f);
    adjust("Osc 4 tune", .52f);
    adjust("Osc 1 level", .4f);
    adjust("Filter amount", .72f);
    adjust("Filter attack", .3f);
    adjust("Amp decay", .24f);
    adjust("Amp sustain", .48f);
    adjust("Noise", .07f);
    MemoryBlock customState;
    custom->getStateInformation(customState);
    auto customAudio = play(*custom);
    auto detailRecall = create();
    detailRecall->setStateInformation(customState.getData(),
                                      int(customState.getSize()));
    check(customAudio != normal && play(*detailRecall) == customAudio,
          "oscillator and envelope recall");
    std::cout << "Four oscillators, mixer and envelope audio recall PASS"
              << std::endl;
    if (argc == 3 && String(argv[2]) != "demo") {
      auto file = [&](String suffix) {
        return File::getCurrentWorkingDirectory().getChildFile(
            "build/v11-" + String(rate) + suffix);
      };
      auto audioBytes = customAudio.size() * sizeof(float);
      if (String(argv[2]) == "export11") {
        check(list[0]->version == "0.11.0", "legacy version");
        check(
            file(".state").replaceWithData(customState.getData(),
                                           customState.getSize()) &&
                file(".audio").replaceWithData(customAudio.data(), audioBytes),
            "legacy export");
        continue;
      }
      MemoryBlock prior, samples;
      check(file(".state").loadFileAsData(prior) &&
                file(".audio").loadFileAsData(samples),
            "legacy fixture");
      auto migrated = create();
      for (auto *param : migrated->getParameters())
        if (param->getName(64) == "VCA mode")
          param->setValueNotifyingHost(1);
      migrated->setStateInformation(prior.getData(), int(prior.getSize()));
      auto rendered = play(*migrated);
      check(samples.getSize() == audioBytes &&
                std::memcmp(rendered.data(), samples.getData(), audioBytes) ==
                    0,
            "legacy sound changed");
      std::cout << rate << " Hz 0.11.0 state to " << list[0]->version
                << " sample-identical PASS" << std::endl;
    }
    custom = create();
    adjust("Paraphonic unison", .25f);
    MemoryBlock pairedState;
    custom->getStateInformation(pairedState);
    auto paired = play(*custom);
    check(paired != normal, "unison selector inactive");
    custom = create();
    custom->setStateInformation(pairedState.getData(),
                                int(pairedState.getSize()));
    check(play(*custom) == paired, "unison recall");
    custom = create();
    adjust("Paraphonic unison", .5f);
    check(play(*custom) != paired, "release update inactive");
    std::cout << rate
              << " Hz paired voicing, release update and state recall PASS"
              << std::endl;
    custom = create();
    adjust("Mixer curve", 1);
    auto colored = play(*custom);
    check(colored != normal, "mixer model inactive");
    custom = create();
    adjust("Pitch variance", .4f);
    adjust("Oscillator drift", .35f);
    adjust("Tune span", 7.f / 24);
    adjust("Osc 2 tune", .62f);
    adjust("Noise", .09f);
    adjust("Noise high pass", .46f);
    adjust("Mixer curve", 1);
    MemoryBlock mixState;
    custom->getStateInformation(mixState);
    auto varied = play(*custom);
    check(varied != colored, "mix settings");
    custom = create();
    custom->setStateInformation(mixState.getData(), int(mixState.getSize()));
    check(play(*custom) == varied, "mixer + tuning state recall");
    std::cout << rate << " Hz asymmetric onset and tuning recall PASS"
              << std::endl;
    custom = create();
    adjust("Filter trigger", .2f);
    adjust("Attenuator 1 input", 3.f / 18);
    adjust("Attenuator 1 destination", 1.f / 16);
    adjust("Attenuator 1 amount", .25f);
    MemoryBlock cvState;
    custom->getStateInformation(cvState);
    auto swept = play(*custom);
    check(swept != normal, "silent utility");
    custom = create();
    custom->setStateInformation(cvState.getData(), int(cvState.getSize()));
    check(play(*custom) == swept, "CV state recall");
    custom = create();
    adjust("Amp trigger", .1f);
    AudioBuffer<float> disconnected(2, 512);
    MidiBuffer cvKey;
    cvKey.addEvent(MidiMessage::noteOn(1, 55, .8f), 0);
    for (int i = 0; i < 8; i++) {
      disconnected.clear();
      custom->processBlock(disconnected, cvKey);
      cvKey.clear();
      check(disconnected.getMagnitude(0, 512) < 1e-7, "gate override");
    }
    adjust("Amp trigger", 0);
    custom->processBlock(disconnected, cvKey);
    check(disconnected.getMagnitude(0, 512) > .001f, "held keyboard reconnect");
    std::cout << rate
              << " Hz CV loop, attenuator recall and amp gate override PASS"
              << std::endl;
    if (rate == 48000) {
      custom = create();
      adjust("Weight", .6f);
      check(play(*custom) == normal, "bypass mismatch");
      for (auto name :
           {"Weight", "Bite", "Bloom", "Motion FX", "Octave sub", "Low drive",
            "High drive", "Compress", "Bell gain", "Chorus", "Reverb",
            "Stereo width", "Soft clip", "Output trim"}) {
        custom = create();
        adjust("Rack on", 1);
        adjust(name, .79f);
        auto wet = play(*custom, .9f, false, false, true);
        check(wet != normal, name);
      }
      custom = create();
      adjust("Rack on", 1);
      adjust("Bloom", .68f);
      adjust("Weight", .44f);
      adjust("VCF 1 input", .5f);
      adjust("Delay 2 input", .9f);
      MemoryBlock rackState;
      custom->getStateInformation(rackState);
      auto rackSound = play(*custom, .9f, false, false, true);
      custom = create();
      custom->setStateInformation(rackState.getData(),
                                  int(rackState.getSize()));
      check(play(*custom, .9f, false, false, true) == rackSound, "rack recall");
      custom = create();
      adjust("VCF 1 input", 1.f / 8);
      adjust("VCF 2 input", 1.f / 9);
      AudioBuffer<float> muted(2, 512);
      MidiBuffer key;
      key.addEvent(MidiMessage::noteOn(1, 55, .8f), 0);
      for (int b = 0; b < 20; b++) {
        muted.clear();
        custom->processBlock(muted, key);
        key.clear();
        check(muted.getMagnitude(0, 512) < 1e-7, "filter override leak");
      }
      std::cout << "Rack bypass, effects, macros, insert recall and dual VCF "
                   "disconnect PASS"
                << std::endl;
      // Reset needs four overlapping notes to exercise all four oscillators.
      fullChord = true;
      auto chordBaseline = play(*create());
      auto renderEdit = [&](String label, float value, bool filter) {
        custom = create();
        if (filter)
          adjust("Filter amount", .64f);
        adjust(label, value);
        return play(*custom);
      };
      auto reference = renderEdit("Filter amount", .64f, false);
      int tested = 0;
      for (int i = 1; i <= 4; ++i)
        for (auto suffix : {" waveform", " range", " tune", " level"}) {
          String label = "Osc " + String(i) + suffix;
          check(renderEdit(label, .68f, false) != chordBaseline, label.toRawUTF8());
          ++tested;
        }
      for (auto label : {"Filter attack", "Filter decay", "Filter sustain",
                         "Filter release", "Amp decay", "Amp sustain", "Attack",
                         "Release", "Noise", "Filter amount"}) {
        bool filter = String(label).startsWith("Filter ") &&
                      String(label) != "Filter amount";
        check(renderEdit(label, .24f, filter) != (filter ? reference : chordBaseline),
              label);
        ++tested;
      }
      std::cout << tested << " individual Sound controls affect the render PASS"
                << std::endl;
      for (int i = 1; i <= 4; i++) {
        String label = "Osc " + String(i);
        custom = create();
        adjust(label + " mod source", (i % 4 + 1) / 8.f);
        adjust(label + " linear FM", .55f);
        check(play(*custom) != chordBaseline, "linear FM");
        auto pulse = [&](float depth) {
          custom = create();
          adjust("Wave", 1);
          adjust(label + " mod source", .875f);
          adjust(label + " pulse depth", depth);
          return play(*custom);
        };
        check(pulse(.5f) != pulse(.62f), "individual PWM");
        auto separate = [&](float fm, float pwm, float hz) {
          custom = create();
          adjust("Wave", 1);
          adjust(label + " mod source", fm);
          adjust(label + " PWM source", pwm);
          adjust(label + " pulse depth", .62f);
          adjust(label + " linear FM", hz);
          return play(*custom);
        };
        auto linked = separate(.875f, 0, .5f);
        check(linked == separate(0, 8.f / 9, .5f) &&
                  linked != separate(.875f, 1, .5f),
              "PWM source isolation");
        check(separate(.875f, 1, .56f) != separate(0, 1, .56f),
              "independent FM source");
      }
      custom = create();
      adjust("Osc 2 input", 1.f / 7);
      adjust("Osc 3 input", 1.f / 7);
      auto multiplied = play(*custom);
      check(multiplied != chordBaseline, "oscillator mult");
      custom = create();
      adjust("Osc 1 gain source", 2.f / 7);
      adjust("Osc 1 gain depth", 1);
      check(play(*custom, .2f) != chordBaseline, "modulated gain");
      fullChord = false;
      std::cout << "Four linear FM and PWM inputs, mixer substitution, mult "
                   "and gain CV PASS"
                << std::endl;
      custom = create();
      custom->releaseResources();
      auto layout = custom->getBusesLayout();
      check(layout.inputBuses.size() == 1 && layout.outputBuses.size() == 8,
            "VST3 bus count");
      layout.inputBuses.getReference(0) = AudioChannelSet::stereo();
      for (auto &bus : layout.outputBuses)
        bus = AudioChannelSet::stereo();
      check(custom->setBusesLayout(layout), "host bus activation");
      custom->prepareToPlay(rate, 512);
      for (int i = 1; i <= 4; i++)
        adjust("Osc " + String(i) + " input", i == 1 ? 5.f / 7 : 1.f);
      AudioBuffer<float> routedBlock(16, 512);
      MidiBuffer midiIn;
      float peaks[16]{};
      adjust("Always send clock", 1);
      for (int block = 0; block < 55; block++) {
        routedBlock.clear();
        midiIn.clear();
        if (!block)
          midiIn.addEvent(MidiMessage::noteOn(1, 52, .8f), 0);
        if (block > 2 && block < 18)
          for (int j = 0; j < 512; j++)
            routedBlock.setSample(0, j,
                                  .25f * std::sin(.08f * (j + block * 512)));
        custom->processBlock(routedBlock, midiIn);
        for (int ch = 0; ch < 2; ch++)
          for (int j = 0; j < 512; j++)
            check(routedBlock.getSample(ch, j) ==
                      routedBlock.getSample(ch + 12, j),
                  "pre-volume unity");
        if (block < 3)
          check(routedBlock.getMagnitude(0, 0, 512) < 1e-7,
                "external bus leak");
        for (int ch = 0; ch < 16; ch++)
          peaks[ch] = std::max(peaks[ch], routedBlock.getMagnitude(ch, 0, 512));
      }
      for (float peak : peaks)
        check(peak > .00001f && peak < 1, "silent or clipped route bus");
      std::cout << "Host external stereo input, stereo main, four oscillator "
                   "taps delay, VCF, mixer and clock taps PASS"
                << std::endl;
      custom = create();
      custom->releaseResources();
      check(custom->setBusesLayout(layout), "delay input layout");
      custom->prepareToPlay(rate, 512);
      adjust("Delay source", 2.f / 3);
      adjust("Clock", 5.f / 6);
      adjust("Left division", .5f);
      adjust("Delay circuit", 1);
      adjust("Delay", 1);
      adjust("Delay motion", 0);
      adjust("Feedback", 0);
      adjust("Delay 1 input", .3f);
      adjust("Delay 2 input", .3f);
      int hits[2]{-1, -1};
      for (int start = 0; start < 2 * rate; start += 512) {
        routedBlock.clear();
        midiIn.clear();
        for (int j = 0; j < 512; j++) {
          int n = start + j;
          if (n % (rate * 2 / 5) < 4)
            routedBlock.setSample(0, j, .75f);
          if (n == rate * 7 / 5)
            routedBlock.setSample(1, j, .65f);
        }
        custom->processBlock(routedBlock, midiIn);
        for (int ch = 0; ch < 2; ch++)
          for (int j = 0; j < 512; j++)
            if (hits[ch] < 0 && std::abs(routedBlock.getSample(ch, j)) > 1e-5f)
              hits[ch] = start + j;
      }
      std::cout << rate << " Hz VST3 external L clock, R impulse, wet onsets "
                << hits[0] << " / " << hits[1] << std::endl;
      check(std::abs(hits[0] - rate * 8 / 5) <= 2 &&
                std::abs(hits[1] - rate * 9 / 5) <= 2,
            "external delay timing");
      custom = create();
      for (int i = 1; i <= 4; i++)
        adjust("Osc " + String(i) + " level", 0);
      adjust("Wide filter", 1);
      adjust("VCA mode", 1);
      adjust("Resonance", 1);
      AudioBuffer<float> ring(2, 512);
      MidiBuffer empty;
      int edges = 0;
      float prev = 0;
      for (int block = 0; block < 96; block++) {
        ring.clear();
        custom->processBlock(ring, empty);
        for (int i = 0; i < 512; i++) {
          float v = ring.getSample(1, i);
          check(std::isfinite(v) && std::abs(v) < 1,
                "unstable self oscillation");
          if (block >= 48 && prev <= 0 && v > 0)
            edges++;
          prev = v;
        }
      }
      check(std::abs(edges - 1024) < 5 && ring.getMagnitude(0, 512) > .001f,
            "silent mixer resonance tone");
      std::cout << "Wide filter silent mixer 2 kHz self-oscillation PASS"
                << std::endl;
      auto modulated = [&](String name, float v, bool wheel = true,
                           float wave = 0.f) {
        custom = create();
        adjust("Wave", wave);
        adjust(name, v);
        return play(*custom, .9f, false, wheel);
      };
      auto sine = modulated("Main shape", 0);
      check(sine != normal, "CC1 wheel inactive");
      std::vector<std::vector<float>> shapes{sine};
      for (int i = 1; i <= 6; i++) {
        auto next = modulated("Main shape", i / 6.f);
        for (auto &old : shapes)
          check(next != old, "duplicate modulation");
        shapes.push_back(std::move(next));
      }
      check(modulated("Pitch group", .5f) != modulated("Pitch group", 1),
            "pitch group");
      check(modulated("Pitch amount", 0) == normal, "pitch depth");
      check(modulated("Main rate", 1) != sine &&
                modulated("Cutoff amount", .72f) != sine,
            "rate or cutoff");
      check(modulated("Wheel floor", .65f, false) != normal,
            "keyboard wheel floor");
      for (float wave : {.25f, 1.f})
        check(modulated("PWM amount", 0, true, wave) !=
                  modulated("PWM amount", 1, true, wave),
              "PWM");
      auto aux = modulated("Aux cutoff", .68f, false);
      custom = create();
      adjust("Aux cutoff", .68f);
      adjust("Aux shape", 1);
      adjust("Aux rate", 1);
      check(aux != normal && play(*custom) != aux, "auxiliary LFO");
      custom = create();
      adjust("Velocity depth", .8f);
      auto hard = play(*custom);
      custom = create();
      adjust("Velocity depth", .8f);
      check(hard != normal && hard != play(*custom, .15f), "velocity mapping");
      custom = create();
      adjust("Pressure depth", .25f);
      auto after = play(*custom, .9f, true);
      check(after != normal, "pressure mapping");
      custom = create();
      adjust("Main shape", 1);
      adjust("Wheel floor", .6f);
      adjust("Velocity target", 5.f / 11);
      adjust("Velocity depth", .65f);
      adjust("Pressure target", .7f);
      adjust("Pressure depth", .3f);
      MemoryBlock modState;
      custom->getStateInformation(modState);
      auto express = play(*custom, .65f, true);
      custom = create();
      custom->setStateInformation(modState.getData(), int(modState.getSize()));
      check(play(*custom, .65f, true) == express, "modulation recall");
      std::cout << "Seven main shapes, pitch groups, CC1, PWM, auxiliary "
                   "modulation, velocity, channel pressure and recall PASS"
                << std::endl;
      auto flow = [&](String name, float v) {
        custom = create();
        adjust(name, v);
        return play(*custom);
      };
      for (int i = 1; i <= 3; i++) {
        fullChord = true;
        auto sound = [&](bool active, bool link) {
          custom = create();
          adjust("Osc " + String(i + 1) + " tune", .81f);
          adjust("Hard sync", active ? 1.f : 0.f);
          adjust("Sync " + String(i) + " to " + String(i + 1),
                 link ? 1.f : 0.f);
          return play(*custom);
        };
        auto baseline = sound(false, false);
        check(sound(false, true) == baseline &&
                  sound(true, false) == baseline &&
                  sound(true, true) != baseline,
              "hard sync gating");
      }
      custom = create();
      adjust("Hard sync", 1);
      for (int i = 1; i <= 3; i++) {
        adjust("Sync " + String(i) + " to " + String(i + 1), 1);
        adjust("Osc " + String(i + 1) + " tune", .75f);
      }
      MemoryBlock syncState;
      custom->getStateInformation(syncState);
      auto chain = play(*custom);
      custom = create();
      custom->setStateInformation(syncState.getData(),
                                  int(syncState.getSize()));
      check(play(*custom) == chain, "sync chain recall");
      fullChord = false;
      std::cout << "Hard sync master bypass, three adjacent links and chain "
                   "recall PASS"
                << std::endl;
      auto split = flow("VCA mode", .5f);
      bool leftChanged = false;
      for (size_t i = 0; i < normal.size(); i += 2) {
        leftChanged |= normal[i] != split[i];
        check(normal[i + 1] == split[i + 1], "split right channel");
      }
      check(leftChanged, "split left channel");
      for (auto label : {"Filter mode", "Key tracking", "Fine tune", "Glide",
                         "Detune", "Volume", "Trigger"})
        check(flow(label, .62f) != normal, label);
      custom = create();
      adjust("VCA mode", 1);
      AudioBuffer<float> b(2, 512);
      b.clear();
      MidiBuffer m;
      custom->processBlock(b, m);
      check(b.getMagnitude(0, 512) > .0001f, "silent drone");
      adjust("VCA mode", 0);
      for (int j = 0; j < 12; j++)
        custom->processBlock(b, m);
      check(b.getMagnitude(0, 512) < .00001f, "drone disengage");
      custom = create();
      adjust("Resonance link", 1);
      adjust("Resonance 2", .68f);
      auto separate = play(*custom);
      bool rightChanged = false;
      for (size_t i = 0; i < normal.size(); i += 2) {
        check(normal[i] == separate[i], "res2 changed left");
        rightChanged |= normal[i + 1] != separate[i + 1];
      }
      check(rightChanged, "res2 did not change right");
      std::cout << "Split and independent resonance channel isolation, drone, "
                   "filter, trigger, tune, tracking, glide and level PASS"
                << std::endl;
      auto glidePhrase = [&](float time, float legato, bool overlap) {
        custom = create();
        adjust("Glide", time);
        adjust("Legato glide", legato);
        std::vector<float> data;
        for (int i = 0; i < 35; ++i) {
          b.clear();
          m.clear();
          if (i == 0 || i == 24)
            m.addEvent(MidiMessage::noteOn(1, i == 0 ? 48 : 67, .9f), 0);
          if (i == 2 && !overlap)
            m.addEvent(MidiMessage::noteOff(1, 48), 0);
          custom->processBlock(b, m);
          data.insert(data.end(), b.getReadPointer(0),
                      b.getReadPointer(0) + 512);
        }
        return data;
      };
      auto dry = glidePhrase(0, 0, false);
      check(glidePhrase(.45f, 1, false) == dry &&
                glidePhrase(.45f, 0, false) != dry &&
                glidePhrase(.45f, 1, true) != glidePhrase(0, 1, true),
            "legato glide behavior");
      custom = create();
      adjust("10 s envelopes", 1);
      adjust("Release", 1);
      MemoryBlock full;
      custom->getStateInformation(full);
      custom = create();
      custom->setStateInformation(full.getData(), int(full.getSize()));
      float tail = 0;
      for (int j = 0; j < 950; j++) {
        b.clear();
        m.clear();
        if (!j)
          m.addEvent(MidiMessage::noteOn(1, 52, .9f), 0);
        if (j == 4)
          m.addEvent(MidiMessage::noteOff(1, 52), 0);
        custom->processBlock(b, m);
        if (j == 900)
          tail = b.getMagnitude(0, 512);
      }
      check(tail > 1.e-6f && b.getMagnitude(0, 512) < 1.e-7f,
            "extended release recall");
      custom = create();
      for (int j = 0; j < 48; j++) {
        b.clear();
        m.clear();
        if (!j)
          m.addEvent(MidiMessage::noteOn(1, 52, .9f), 0);
        adjust("Filter mode", float((j / 4) % 3) * .5f);
        custom->processBlock(b, m);
        for (int frame = 0; frame < 512; ++frame) {
          auto left = b.getSample(0, frame), right = b.getSample(1, frame);
          check(std::isfinite(left) && std::isfinite(right) &&
                    std::abs(left) < 1 && std::abs(right) < 1,
                "route transition");
          if ((j / 4) % 3 != 2 && frame > 320)
            check(left == right, "series or parallel mismatch");
        }
      }
      std::cout << "Legato versus separated glide, 10 s release recall and "
                   "live filter transitions PASS"
                << std::endl;
      struct Clock final : AudioPlayHead {
        Optional<PositionInfo> getPosition() const override {
          PositionInfo info;
          info.setBpm(120.);
          return info;
        }
      } clock;
      if (argc == 3 && String(argv[2]) == "demo") {
        // Same MIDI phrase, 120 BPM, one fixed output gain over all three
        // takes.
        const int length = 5 * rate;
        AudioBuffer<float> demo(2, length * 3);
        for (int take = 0; take < 3; ++take) {
          custom = create();
          custom->setPlayHead(&clock);
          adjust("Voice mode", 0);
          adjust("Cutoff", .35f);
          adjust("Filter amount", .68f);
          adjust("Osc 2 waveform", .6f);
          adjust("Osc 3 range", .25f);
          adjust("Osc 4 level", .46f);
          adjust("Resonance", .46f);
          if (take > 0) {
            adjust("Glide", .32f);
            adjust("Legato glide", 1);
            adjust("Key tracking", .55f);
            adjust("VCA mode", .5f);
            adjust("Resonance link", 1);
            adjust("Resonance 2", .65f);
          }
          if (take == 2) {
            adjust("Delay", .53f);
            adjust("Feedback", .57f);
            adjust("Feedback path", 1);
            adjust("Clock", .5f);
            adjust("Delay spacing", .584f);
          }
          int notes[]{45, 52, 57, 60, 64, 59, 52, 48, 45, 52, 55, 59, 57, 52};
          for (int frame = 0; frame < length; frame += 512) {
            b.clear();
            m.clear();
            for (int i = 0; i < int(std::size(notes)); i++) {
              int start = i * 12000, end = start + (i % 3 == 0 ? 13500 : 9300);
              if (start >= frame && start < frame + 512)
                m.addEvent(MidiMessage::noteOn(1, notes[i], .86f),
                           start - frame);
              if (end >= frame && end < frame + 512)
                m.addEvent(MidiMessage::noteOff(1, notes[i]), end - frame);
            }
            custom->processBlock(b, m);
            for (int ch = 0; ch < 2; ++ch)
              demo.copyFrom(ch, take * length + frame, b, ch, 0,
                            std::min(512, length - frame));
          }
          custom->setPlayHead(nullptr);
          demo.applyGainRamp((take + 1) * length - 4800, 4800, 1.f, 0.f);
        }
        float maximum = demo.getMagnitude(0, demo.getNumSamples());
        check(maximum > .01f && maximum < 1, "demo peak");
        demo.applyGain(.75f / maximum);
        auto file = File::getCurrentWorkingDirectory().getChildFile(
            "build/Bentriarch-12.wav");
        auto out = file.createOutputStream();
        check(out != nullptr, "demo stream");
        out->setPosition(0);
        out->truncate();
        std::unique_ptr<OutputStream> stream = std::move(out);
        auto writer = WavAudioFormat().createWriterFor(
            stream, AudioFormatWriterOptions{}
                        .withSampleRate(rate)
                        .withNumChannels(2)
                        .withBitsPerSample(24));
        check(writer && writer->writeFromAudioSampleBuffer(
                            demo, 0, demo.getNumSamples()),
              "demo write");
        std::cout << "15 s Flow demo rendered through loaded VST3" << std::endl;
      }
      auto arpPhrase = [&](int block, float order, float octaves) {
        custom = create();
        custom->releaseResources();
        custom->setRateAndBufferSizeDetails(rate, block);
        custom->prepareToPlay(rate, block);
        custom->setPlayHead(&clock);
        adjust("Arpeggiator", 1);
        adjust("Direction", order);
        adjust("Octaves", octaves);
        adjust("Release", 0);
        adjust("Arp gate", .35f);
        std::vector<float> result;
        for (int at = 0; at < 96000; at += block) {
          AudioBuffer<float> audio(2, block);
          audio.clear();
          MidiBuffer notes;
          if (at == 0)
            for (int key : {55, 48, 59})
              notes.addEvent(MidiMessage::noteOn(1, key, .8f), 0);
          if (at <= 72000 && at + block > 72000)
            for (int key : {55, 48, 59})
              notes.addEvent(MidiMessage::noteOff(1, key), 72000 - at);
          custom->processBlock(audio, notes);
          result.insert(result.end(), audio.getReadPointer(0),
                        audio.getReadPointer(0) + std::min(96000 - at, block));
        }
        custom->setPlayHead(nullptr);
        for (int f = 0; f < 72000; f += 6000) {
          check(FloatVectorOperations::findMaximum(result.data() + f, 2000) >
                    .001f,
                "arp attack");
          check(FloatVectorOperations::findMaximum(result.data() + f + 4000,
                                                   1800) < 1.e-7,
                "arp gate");
        }
        check(FloatVectorOperations::findMaximum(result.data() + 73000, 22000) <
                  1.e-7,
              "arp stuck note");
        return result;
      };
      auto ordered = arpPhrase(512, 0, 0);
      check(ordered == arpPhrase(127, 0, 0) &&
                ordered != arpPhrase(512, .5f, 0) &&
                ordered != arpPhrase(512, 1, 0) &&
                ordered != arpPhrase(512, 0, 1),
            "arp order and buffer");
      std::cout << "Arpeggiator clock, gate, three directions, octave span, "
                   "release and 127 vs 512 frames PASS"
                << std::endl;
      auto impulse = [&](float division, float freeTime, float offset,
                         float cross) {
        custom = create();
        custom->setPlayHead(&clock);
        adjust("Delay", 1);
        adjust("Delay motion", 0);
        adjust("Delay spacing", offset);
        adjust("Feedback path", cross);
        adjust("Clock", division);
        adjust("Delay time", freeTime);
        std::vector<float> output;
        for (int j = 0; j < 90; ++j) {
          b.clear();
          m.clear();
          if (j == 0)
            m.addEvent(MidiMessage::noteOn(1, 52, .9f), 0);
          if (j == 1)
            m.addEvent(MidiMessage::noteOff(1, 52), 0);
          custom->processBlock(b, m);
          for (int i = 0; i < 512; i++)
            for (int ch = 0; ch < 2; ch++)
              output.push_back(b.getSample(ch, i));
        }
        custom->setPlayHead(nullptr);
        return output;
      };
      auto synced = impulse(.5f, 0, .5f, .5f);
      auto free = impulse(0, 215.f / 745.f, .5f, .5f);
      check(free == synced && free != impulse(0, 0, .5f, .5f),
            "120 BPM eighth note");
      check(free != impulse(.5f, 0, .55f, .5f) &&
                free != impulse(.5f, 0, .5f, 1),
            "delay offset or ping pong");
      std::cout << "120 BPM host eighth note matches 250 ms free delay, "
                   "spacing and ping pong PASS"
                << std::endl;
    }
    auto warm = create();
    bool found = false;
    for (auto *parameter : warm->getParameters()) {
      if (parameter->getName(64) == "Ember") {
        parameter->setValueNotifyingHost(1.f);
        found = true;
      }
    }
    check(found, "Ember parameter");
    MemoryBlock warmState;
    warm->getStateInformation(warmState);
    auto warmAudio = play(*warm);
    check(warmAudio != normal, "Ember sound");
    auto restored = create();
    restored->setStateInformation(warmState.getData(),
                                  int(warmState.getSize()));
    check(play(*restored) == warmAudio, "Ember recall");
    warm->releaseResources();
    restored->releaseResources();
    for (int block : {32, 64, 127, 128, 256, 512, 1024}) {
      auto live = create();
      live->releaseResources();
      live->setRateAndBufferSizeDetails(rate, block);
      live->prepareToPlay(rate, block);
      AudioBuffer<float> audio(2, block);
      MidiBuffer events;
      auto *freq = findCut(*live);
      float peak = 0, tail = 0;
      for (int start = 0; start < rate; start += block) {
        audio.clear();
        events.clear();
        if (start == 0)
          events.addEvent(MidiMessage::noteOn(1, 60, .75f), block / 2);
        if (start <= rate / 3 && rate / 3 < start + block)
          events.addEvent(MidiMessage::noteOff(1, 60), rate / 3 - start);
        if (start < rate / 3)
          freq->setValueNotifyingHost(.2f + .7f * 3 * start / rate);
        live->processBlock(audio, events);
        for (int i = 0; i < block; i++) {
          float v = audio.getSample(0, i);
          check(std::isfinite(v) && std::abs(v) < 1, "automation stability");
          if (start == 0 && i < block / 2)
            check(std::abs(v) < 1e-6, "early note");
          peak = std::max(peak, std::abs(v));
          if (start > rate * .85)
            tail = std::max(tail, std::abs(v));
        }
      }
      check(peak > .001 && tail < 1.e-5, "stuck note");
      live->releaseResources();
    }
    std::cout << "Buffer sweep 32/64/127/128/256/512/1024 PASS" << std::endl;
    check(first->hasEditor(), "missing editor");
    std::unique_ptr<AudioProcessorEditor> editor(first->createEditorIfNeeded());
    check(editor && editor->getWidth() > 0, "editor creation");
    std::cout << rate << " Hz PASS including Ember recall, " << saved.getSize()
              << " state bytes, " << editor->getWidth() << "x"
              << editor->getHeight() << " editor" << std::endl;
    first->editorBeingDeleted(editor.get());
    editor.reset();
    for (auto *p : {first.get(), second.get(), third.get()})
      p->releaseResources();
  }
  return 0;
} catch (const std::exception &e) {
  std::cerr << e.what() << std::endl;
  return 1;
}
