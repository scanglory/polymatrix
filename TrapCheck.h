#pragma once
#include "Atlanta.h"
#include "ControlVoltage.h"
// Test the shipping VST3 via the host. Use the native parameter definitions to
// translate musician-facing units to the normalized values used by the host.
inline void renderTrap(AudioPluginFormatManager &manager,
                       const PluginDescription &desc, bool atlanta = false,
                       bool rack = false, bool cv = false, bool mix = false,
                       bool echo = false, int steps = 0) {
  const int rate = 48000, step = atlanta ? 5625 : 5000,
            length = atlanta ? 256 * step : 128 * step + 2 * rate;
  auto folder = File::getCurrentWorkingDirectory().getChildFile(
      steps     ? (steps == 1 ? "build/plain" : "build/steps")
      : echo    ? "build/echo"
      : mix     ? "build/mix"
      : cv      ? "build/cv"
      : rack    ? "build/rack"
      : atlanta ? "build/atlanta"
                : "build/trap");
  check(folder.createDirectory().wasOk(), "trap directory");
  std::unique_ptr<AudioProcessor> reference(createPluginFilter());
  for (int part = 0; part < (atlanta ? 4 : 3); part++) {
    if ((steps && part != 2) || (echo && part != 1) || (cv && part != 2) ||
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
    if (atlanta) {
      atlantaPart(part, set, note);
      if (steps) {
        set("voices", 0);
        set("attack", 3);
        set("release", 80);
        set("arpOn", 1);
        set("arpGate", 54);
        set("tapBpm", 128);
        set("swing", 56);
        set("arpOrder", 1);
        set("repeatEnds", 0);
        set("mainHz", .07f);
        set("wet", .21f);
        set("feedback", .25f);
        set("echoCircuit", 2);
        set("echoClock", 1);
        set("division", 4);
        set("echoLeft", 3);
        if (steps == 2) {
          set("signal0", 1);
          set("signal4", ControlVoltage::sampleHold);
          set("signal6", ControlVoltage::cut1);
          set("signal7", .47f);
          set("signal8", ControlVoltage::sampleHold);
          set("signal10", ControlVoltage::cut2);
          set("signal11", .35f);
          set("signal12", ControlVoltage::auxTriangle);
          set("signal14", ControlVoltage::mix);
          set("signal15", .13f);
        }
      }
      if (echo) {
        set("echoCircuit", 2);
        set("echoClock", 1);
        set("tapBpm", 128);
        set("division", 4);
        set("echoLeft", 3);
      }
      if (mix) {
        // Isolate mixer changes on bass, oscillator movement on chords.
        if (part == 0)
          set("mixerCurve", 1);
        else {
          set("pitchVar", 12.f);
          set("pitchWander", 4.f);
        }
      }
      if (cv) {
        // Four filter pulses per bar with a slower counter-motion on the right.
        set("utility0", 2);
        set("filterAttack", 52);
        set("filterRelease", 416.75f);
        set("utility2", 3);
        set("utility4", 1);
        set("utility5", .63f);
        set("utility6", 2);
        set("utility8", 2);
        set("utility9", -.27f);
        set("auxRate", .5333333f);
        set("utility10", 3);
        set("utility12", 5);
        set("utility13", -.72f);
      }
      if (rack) {
        set("fxOn", 1);
        if (part == 0) {
          set("fxWeight", .62f);
          set("fxBite", .48f);
          set("fxComp", .16f);
          set("fxSub", .04f);
        } else {
          set("fxMotion", part == 1 ? .54f : .36f);
          set("fxSpace", part == 1 ? .94f : .68f);
          set("fxBite", .16f);
          set("fxFreq", 2300);
          set("fxGain", 2.5f);
        }
      }
    } else {
      set("wave", 3);
      set("voices", part == 2 ? 2 : 0);
      if (part == 0) {
        set("spread", 0);
        set("space", 0);
        set("cutoff", 410);
        set("res", .06f);
        set("drive", 2.15f);
        set("attack", 3);
        set("ampDecay", 870);
        set("ampSustain", .32f);
        set("release", 94);
        set("osc2Shape", 3);
        set("osc2Level", .42f);
        set("osc3Level", .14f);
        set("osc3Range", 3);
        set("osc4Level", 0);
        set("glide", 84);
        set("legatoGlide", 1);
        set("filterAttack", 2);
        set("filterDecay", 63);
        set("filterSustain", 0);
        for (int i = 0; i < 3; i++)
          set("patch_2_" + String(i), 1);
        for (int p : {0, 64}) {
          note(p, 29, 6);
          note(p + 7, 29, 2);
          note(p + 10, 29, 3.25);
          note(p + 13, 41, 1.7);
          note(p + 16, 25, 5);
          note(p + 22, 25, 1.4);
          note(p + 26, 32, 2.25);
          note(p + 28, 29, 2.3);
          note(p + 32, 27, 5.5);
          note(p + 38, 27, 1);
          note(p + 41, 39, 2.25);
          note(p + 43, 27, 3);
          note(p + 48, 24, 6);
          note(p + 55, 24, 2);
          note(p + 58, 36, 1.25);
          note(p + 59, 29, p ? 2.5 : 3.6);
        }
      } else if (part == 1) {
        set("osc2Range", 4);
        set("osc2Level", .3f);
        set("osc3Range", 3);
        set("osc3Tune", 702);
        set("osc3Level", .41f);
        set("osc4Shape", 3);
        set("osc4Level", .25f);
        set("cutoff", 1450);
        set("envDepth", 2);
        set("filterAttack", 2);
        set("attack", 2);
        set("ampDecay", 365);
        set("ampSustain", .065f);
        set("release", 325);
        set("wet", .30f);
        set("timeMs", 312.5f);
        set("offsetMs", -104);
        set("cross", 2);
        set("feedback", .35f);
        for (int p : {0, 64}) {
          note(p, 77, 2);
          note(p + 3, 72, 1);
          note(p + 6, 68, 2);
          note(p + 10, 72, 1);
          note(p + 14, 79, 1);
          note(p + 16, 80, 2);
          note(p + 22, 77, 1.5);
          note(p + 25, 72, 2);
          note(p + 30, 68, 1);
          note(p + 32, 75, 2);
          note(p + 35, 70, 1);
          note(p + 38, 67, 1);
          note(p + 43, 70, 2);
          note(p + 48, 72, 2);
          note(p + 54, p ? 80 : 76, 1);
          note(p + 56, 77, 1);
          note(p + 59, 72, 2);
        }
      } else {
        set("wave", 2);
        set("osc2Shape", 1);
        set("osc2Level", .36f);
        set("cutoff", 940);
        set("space", .75f);
        set("attack", 185);
        set("release", 510);
        set("patch_1_6", .12f);
        set("spread", 7);
        int chords[][4] = {{53, 60, 65, 68},
                           {49, 56, 60, 65},
                           {51, 58, 63, 67},
                           {48, 55, 60, 64}};
        for (int i = 0; i < 8; i++)
          for (int key : chords[i % 4])
            note(i * 16, key, i == 7 ? 9 : 13);
      }
    }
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
    auto render = [&](int size) {
      AudioBuffer<float> block(2, size);
      std::vector<float> samples;
      int next = 0;
      for (int start = 0; start < length; start += size) {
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
        for (int frame = 0; frame < std::min(size, length - start); frame++)
          for (int c = 0; c < 2; c++) {
            float v = block.getSample(c, frame);
            check(std::isfinite(v) && std::abs(v) < 1, "trap overload");
            samples.push_back(v);
          }
      }
      return samples;
    };
    auto audio = render(512);
    check(folder.getChildFile(name + ".f32")
              .replaceWithData(audio.data(), audio.size() * sizeof(float)),
          "trap render");
    if (part == 0) {
      synth->releaseResources();
      synth->setRateAndBufferSizeDetails(rate, 127);
      synth->prepareToPlay(rate, 127);
      check(render(127) == audio, "bass block-size mismatch");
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
          auto take = render(512);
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
