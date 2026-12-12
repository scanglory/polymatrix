#include <iostream>
#include <juce_audio_utils/juce_audio_utils.h>
#include <stdexcept>
using namespace juce;
void check(bool pass, const char *label) {
  if (!pass)
    throw std::runtime_error(label);
}
int main(int argc, char **argv) try {
  ScopedJuceInitialiser_GUI init;
  check(argc == 2, "Pass the VST3 bundle path");
  {
    std::unique_ptr<AudioProcessor> native(createPluginFilter());
    std::unique_ptr<AudioProcessorEditor> editor(
        native->createEditorIfNeeded());
    auto toggle = [&](String name) {
      for (auto *child : editor->getChildren())
        if (auto *button = dynamic_cast<TextButton *>(child);
            button && button->getButtonText() == name) {
          button->setToggleState(true, sendNotificationSync);
          check(editor->getHeight() == 704, "panel expansion");
          auto image =
              editor->createComponentSnapshot(editor->getLocalBounds());
          auto file = File::getCurrentWorkingDirectory().getChildFile(
              "build/" + name + ".png");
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
    std::cout << "Native editor expansion and 72 zero-depth defaults PASS"
              << std::endl;
  }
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
    auto play = [&](AudioPluginInstance &p) {
      AudioBuffer<float> b(2, 512);
      MidiBuffer midi;
      std::vector<float> signal;
      float peak = 0;
      for (int i = 0; i < rate / 512; ++i) {
        b.clear();
        midi.clear();
        if (i == 0)
          midi.addEvent(MidiMessage::noteOn(1, 52, .9f), 137);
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
      check(peak > .0005 && std::abs(signal.back()) < 1e-6,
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
    if (rate == 48000) {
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
          check(renderEdit(label, .68f, false) != normal, label.toRawUTF8());
          ++tested;
        }
      for (auto label : {"Filter attack", "Filter decay", "Filter sustain",
                         "Filter release", "Amp decay", "Amp sustain", "Attack",
                         "Release", "Noise", "Filter amount"}) {
        bool filter = String(label).startsWith("Filter ") &&
                      String(label) != "Filter amount";
        check(renderEdit(label, .24f, filter) != (filter ? reference : normal),
              label);
        ++tested;
      }
      std::cout << tested << " individual Sound controls affect the render PASS"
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
    editor.reset();
    for (auto *p : {first.get(), second.get(), third.get()})
      p->releaseResources();
  }
  return 0;
} catch (const std::exception &e) {
  std::cerr << e.what() << std::endl;
  return 1;
}
