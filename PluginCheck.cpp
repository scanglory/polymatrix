#include <iostream>
#include <juce_audio_utils/juce_audio_utils.h>
#include <stdexcept>
using namespace juce;
void check(bool pass, const char *label) {
  if (!pass)
    throw std::runtime_error(label);
}
#include "TrapCheck.h"
int main(int argc, char **argv) try {
  ScopedJuceInitialiser_GUI init;
  check(argc == 2 || argc == 3, "Pass the VST3 bundle path");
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
  if (argc == 3 && String(argv[2]) == "trap") {
    renderTrap(manager, *list[0]);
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
    if (rate == 48000) {
      auto flow = [&](String name, float v) {
        custom = create();
        adjust(name, v);
        return play(*custom);
      };
      for (int i = 1; i <= 3; i++) {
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
    editor.reset();
    for (auto *p : {first.get(), second.get(), third.get()})
      p->releaseResources();
  }
  return 0;
} catch (const std::exception &e) {
  std::cerr << e.what() << std::endl;
  return 1;
}
