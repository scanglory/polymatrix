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
