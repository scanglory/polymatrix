#pragma once
#include "ControlVoltage.h"
#include "FactorySounds.h"
// Test the shipping VST3 via the host. Use the native parameter definitions to
// translate musician-facing units to the normalized values used by the host.
inline void renderTrap(AudioPluginFormatManager &manager,
                       const PluginDescription &desc, bool atlanta = false,
                       bool rack = false, bool cv = false, bool mix = false,
                       bool echo = false, int steps = 0, bool alloy = false,
                       bool anchor = false, bool returns = false) {
  const int rate = 48000, step = atlanta ? 5625 : 5000,
            length = atlanta ? 256 * step : 128 * step + 2 * rate;
  auto folder = File::getCurrentWorkingDirectory().getChildFile(
      returns   ? "build/returns"
      : anchor  ? "build/anchor"
      : alloy   ? "build/alloy"
      : steps   ? (steps == 1 ? "build/plain" : "build/steps")
      : echo    ? "build/echo"
      : mix     ? "build/mix"
      : cv      ? "build/cv"
      : rack    ? "build/rack"
      : atlanta ? "build/atlanta"
                : "build/trap");
  check(folder.createDirectory().wasOk(), "trap directory");
  std::unique_ptr<AudioProcessor> reference(createPluginFilter());
  for (int part = 0; part < (atlanta ? 4 : 3); part++) {
    if ((anchor && part != 0) || (alloy && part != 1) || (steps && part != 2) ||
        (echo && part != 1) || (cv && part != 2) ||
        (mix && part != 0 && part != 2))
      continue;
    String name = part == 0   ? "808"
                  : part == 1 ? "Glass"
                  : part == 2 ? "Dusk"
                              : "Haze";
    String error;
    auto synth = manager.createPluginInstance(desc, rate, 512, error);
    check(synth != nullptr, error.toRawUTF8());
    synth->setRateAndBufferSizeDetails(rate, 512);
    synth->prepareToPlay(rate, 512);
    String recipe;
    auto set = [&](String id, float value) {
      for (auto *p : reference->getParameters()) {
        auto *parameter = dynamic_cast<RangedAudioParameter *>(p);
        if (!parameter || parameter->paramID != id)
          continue;
        auto label = parameter->getName(64);
        for (auto *host : synth->getParameters())
          if (host->getName(64) == label) {
            float normalized = parameter->convertTo0to1(value);
            host->setValueNotifyingHost(normalized);
            recipe << label << " = " << parameter->getText(normalized, 80)
                   << "\n";
            return;
          }
      }
      throw std::runtime_error("trap parameter " + id.toStdString());
    };
    MidiMessageSequence events;
    auto note = [&](double pos, int key, double duration) {
      events.addEvent(
          MidiMessage::noteOn(1, key, .9f).withTimeStamp(pos * 120));
      events.addEvent(
          MidiMessage::noteOff(1, key).withTimeStamp((pos + duration) * 120));
    };
    auto entry = std::find_if(
        std::begin(Factory::bank), std::end(Factory::bank), [&](const auto &s) {
          return s.part == part && s.atlanta == atlanta && s.rack == rack &&
                 s.cv == cv && s.mix == mix && s.echo == echo &&
                 s.steps == steps && s.alloy == alloy && s.anchor == anchor &&
                 s.returns == returns;
        });
    check(entry != std::end(Factory::bank), "missing factory recipe");
    Factory::recipe(*entry, set, note);
    check(folder.getChildFile(name + ".txt").replaceWithText(recipe), "recipe");
    MidiFile score;
    score.setTicksPerQuarterNote(480);
    MidiMessageSequence tempo;
    tempo.addEvent(MidiMessage::tempoMetaEvent(atlanta ? 468750 : 416667));
    score.addTrack(tempo);
    score.addTrack(events);
    auto midiFile = folder.getChildFile(name + ".mid").createOutputStream();
    check(midiFile != nullptr, "midi file");
    midiFile->setPosition(0);
    midiFile->truncate();
    check(score.writeTo(*midiFile), "MIDI export");
    auto render = [&](int size, int frames) {
      AudioBuffer<float> block(2, size);
      std::vector<float> samples;
      int next = 0;
      for (int start = 0; start < frames; start += size) {
        MidiBuffer midi;
        block.clear();
        while (next < events.getNumEvents()) {
          auto &msg = events.getEventPointer(next)->message;
          int time = int(std::round(msg.getTimeStamp() * step / 120));
          if (time >= start + size)
            break;
          midi.addEvent(msg, time - start);
          ++next;
        }
        synth->processBlock(block, midi);
        for (int frame = 0; frame < std::min(size, frames - start); frame++)
          for (int c = 0; c < 2; c++) {
            float v = block.getSample(c, frame);
            check(std::isfinite(v) && std::abs(v) < 1, "trap overload");
            samples.push_back(v);
          }
      }
      return samples;
    };
    auto audio = render(512, length);
    check(folder.getChildFile(name + ".f32")
              .replaceWithData(audio.data(), audio.size() * sizeof(float)),
          "trap render");
    auto *client = synth->getVST3Client();
    check(client != nullptr, "VST3 preset access");
    auto bytes = client->getPreset();
    auto file = folder.getChildFile(name + ".vstpreset");
    check(bytes.getSize() > 48 &&
              file.replaceWithData(bytes.getData(), bytes.getSize()),
          "preset export");
    MemoryBlock readback;
    check(file.loadFileAsData(readback), "preset file");
    auto original = std::move(synth);
    synth = manager.createPluginInstance(desc, rate, 512, error);
    check(synth != nullptr && synth->getVST3Client() != nullptr,
          "preset test instance");
    synth->setRateAndBufferSizeDetails(rate, 512);
    synth->prepareToPlay(rate, 512);
    check(synth->getVST3Client()->setPreset(readback), "preset import");
    auto recalled = render(512, rate * 6);
    double power = 0, noise = 0, peak = 0;
    for (size_t i = 0; i < recalled.size(); i++) {
      double diff = double(recalled[i]) - audio[i];
      power += double(audio[i]) * audio[i];
      noise += diff * diff;
      peak = std::max(peak, std::abs(diff));
    }
    check(power > 1.e-4, "empty preset comparison");
    double relative = std::sqrt(noise / power);
    std::cout << entry->name
              << " VST3 preset, six-second stereo recall, peak error " << peak
              << ", relative RMS " << relative << std::endl;
    // Float parameters can move one representable value on normalisation.
    check(peak < 1.e-4 && relative < 1.e-5, "preset audio differs");
    std::cout << entry->name << " preset recall PASS" << std::endl;
    synth = std::move(original);
    if (part == 0) {
      synth->releaseResources();
      synth->setRateAndBufferSizeDetails(rate, 127);
      synth->prepareToPlay(rate, 127);
      check(render(127, length) == audio, "bass block-size mismatch");
      if (!atlanta) {
        // Audition the same MIDI with an intentionally non-integer follower
        // ratio.
        set("osc2Range", 3);
        set("osc2Tune", 480);
        set("osc2Level", .8f);
        set("sync12", 1);
        for (int enabled : {0, 1}) {
          set("syncEnable", float(enabled));
          synth->releaseResources();
          synth->setRateAndBufferSizeDetails(rate, 512);
          synth->prepareToPlay(rate, 512);
          auto take = render(512, length);
          check(folder.getChildFile(enabled ? "Locked.f32" : "Free.f32")
                    .replaceWithData(take.data(), take.size() * sizeof(float)),
                "sync comparison");
        }
      }
      std::cout << "808 127 vs 512 frames sample-identical PASS" << std::endl;
    }
    std::cout << name << " MIDI and stereo render PASS" << std::endl;
  }
}
