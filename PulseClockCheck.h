#pragma once
// A real stereo input bus carries unipolar pulses. The opposite channel
// carries an unrelated pulse train to catch accidental summing.
inline void pulseClockCheck(AudioPluginFormatManager &manager,
                            const PluginDescription &desc) {
  for (int rate : {44100, 48000, 96000}) {
    auto play = [&](int block, int channel, bool advance, MemoryBlock &state) {
      String error;
      auto p = manager.createPluginInstance(desc, rate, block, error);
      check(p != nullptr, "clock plugin");
      auto layout = p->getBusesLayout();
      layout.inputBuses.getReference(0) = AudioChannelSet::stereo();
      check(p->setBusesLayout(layout), "clock input");
      p->setRateAndBufferSizeDetails(rate, block);
      p->prepareToPlay(rate, block);
      auto set = [&](String name, float value) {
        for (auto *param : p->getParameters())
          if (param->getName(64) == name) {
            param->setValueNotifyingHost(value);
            return;
          }
        throw std::runtime_error(name.toStdString());
      };
      if (!state.getSize()) {
        set("Step clock", .5f * (channel + 1));
        set("Arpeggiator", 1);
        set("Clock input pulses", advance ? 0 : 13.f / 14);
        set("Division", .5f);
        set("Release", 0);
        set("Attack", 0);
        set("Arp gate", .38f);
        set("Tapped tempo", .25f);
        p->getStateInformation(state);
      } else
        p->setStateInformation(state.getData(), int(state.getSize()));
      int start = rate / 16, first = rate / 48, second = rate / 64;
      int change = start + 24 * first, end = change + 24 * second;
      std::vector<float> output;
      for (int at = 0; at < end + rate / 4; at += block) {
        AudioBuffer<float> audio(2, block);
        audio.clear();
        MidiBuffer midi;
        if (!at)
          midi.addEvent(MidiMessage::noteOn(1, 57, .9f), 0);
        for (int i = 0; i < block; ++i) {
          int t = at + i;
          int offset = t < change ? (t - start) % first : (t - change) % second;
          if (t >= start && t < end && offset < 30)
            audio.setSample(channel, i, .8f);
          if (t % 371 < 27)
            audio.setSample(1 - channel, i, .65f);
        }
        p->processBlock(audio, midi);
        output.insert(output.end(), audio.getReadPointer(0),
                      audio.getReadPointer(0) + block);
      }
      output.resize(end + rate / 4);
      auto peak = [&](int a, int b) {
        float result = 0;
        for (int i = a; i < b; ++i) {
          check(std::isfinite(output[i]), "invalid clock audio");
          result = std::max(result, std::abs(output[i]));
        }
        return result;
      };
      check(peak(0, start) < .00001f, "clock before first pulse");
      check(peak(end + rate / 10, end + rate / 4) < .0001f, "clock dropout");
      if (!advance)
        for (int i = 0; i < 8; ++i) {
          int t = i < 4 ? start + 6 * first * i : change + 6 * second * (i - 4);
          int pulse = i < 4 ? first : second;
          check(peak(t + pulse, t + 2 * pulse) > .001f, "missing step");
          check(peak(t + 5 * pulse, t + 6 * pulse) < .0001f, "extra step");
        }
      return output;
    };
    MemoryBlock left, right, direct;
    auto a = play(127, 0, false, left);
    check(a == play(512, 0, false, left), "pulse state and block recall");
    check(a == play(512, 1, false, right), "clock channel mismatch");
    check(a != play(127, 0, true, direct), "one-step bypass");
    std::cout << rate
              << " Hz 24 PPQN, tempo change, L/R isolation, stop, "
                 "127/512 state recall and step bypass PASS"
              << std::endl;
  }
}

// Play the packaged Steps in motion preset from the same 24 PPQN track.
// The MIDI notes supply pitches only. The clock goes into the audio bus.
inline void pulseClockDemo(AudioPluginFormatManager &manager,
                           const PluginDescription &desc, const File &bundle) {
  constexpr int rate = 48000, bar = 90000;
  auto dir = File::getCurrentWorkingDirectory().getChildFile("build/clock");
  check(dir.createDirectory().wasOk(), "clock folder");
  MemoryBlock preset;
  check(bundle.getSiblingFile("Factory sounds/Steps in motion.vstpreset")
            .loadFileAsData(preset),
        "clock preset");
  auto clock = dir.getChildFile("Clock-24PPQN.wav").createInputStream();
  check(clock != nullptr, "clock WAV");
  std::unique_ptr<AudioFormatReader> reader(
      WavAudioFormat().createReaderFor(clock.release(), true));
  AudioBuffer<float> waveform(2, bar * 2);
  check(reader && reader->sampleRate == rate && reader->numChannels == 2 &&
            reader->lengthInSamples == bar * 2 &&
            reader->read(&waveform, 0, bar * 2, 0, true, true),
        "clock decode");
  auto score = dir.getChildFile("Clock-Chords.mid").createInputStream();
  MidiFile song;
  check(score && song.readFrom(*score) && song.getNumTracks() == 1,
        "clock MIDI");
  song.convertTimestampTicksToSeconds();
  MidiBuffer notes;
  for (auto *event : *song.getTrack(0)) {
    const auto &m = event->message;
    if (m.isNoteOnOrOff())
      notes.addEvent(m, int(std::round(m.getTimeStamp() * rate)));
  }
  check(notes.getNumEvents() == 16, "clock MIDI events");
  auto render = [&](int division, int size) {
    String error;
    auto p = manager.createPluginInstance(desc, rate, size, error);
    check(p && p->getVST3Client(), "clock demo instance");
    auto layout = p->getBusesLayout();
    layout.inputBuses.getReference(0) = AudioChannelSet::stereo();
    check(p->setBusesLayout(layout), "clock demo input");
    p->setRateAndBufferSizeDetails(rate, size);
    p->prepareToPlay(rate, size);
    auto file = dir.getChildFile(division == 3 ? "Clock Sixteenth.vstpreset"
                                               : "Clock Triplet.vstpreset");
    auto set = [&](String name, float value) {
      for (auto *param : p->getParameters())
        if (param->getName(64) == name) {
          param->setValueNotifyingHost(value);
          return;
        }
      throw std::runtime_error(name.toStdString());
    };
    if (size == 127) {
      check(p->getVST3Client()->setPreset(preset), "clock preset load");
      set("Step clock", .5f);
      set("Clock input pulses", 13.f / 14);
      set("Division", division / 6.f);
      set("Tapped tempo", 0);
      auto bytes = p->getVST3Client()->getPreset();
      check(bytes.getSize() > 48 &&
                file.replaceWithData(bytes.getData(), bytes.getSize()),
            "clock preset save");
    } else {
      MemoryBlock saved;
      check(file.loadFileAsData(saved) && p->getVST3Client()->setPreset(saved),
            "clock preset restore");
    }
    std::vector<float> samples;
    for (int at = 0; at < bar * 2; at += size) {
      AudioBuffer<float> block(2, size);
      block.clear();
      MidiBuffer midi;
      midi.addEvents(notes, at, size, -at);
      for (int ch = 0; ch < 2; ++ch)
        block.copyFrom(ch, 0, waveform, ch, at, std::min(size, bar * 2 - at));
      p->processBlock(block, midi);
      for (int i = 0; i < std::min(size, 2 * bar - at); ++i)
        for (int ch = 0; ch < 2; ++ch)
          samples.push_back(block.getSample(ch, i));
    }
    return samples;
  };
  for (int div : {3, 4}) {
    auto x = render(div, 127);
    check(x == render(div, 512), "clock demo changed with buffer size");
    check(dir.getChildFile(div == 3 ? "Sixteenth.f32" : "Triplet.f32")
              .replaceWithData(x.data(), x.size() * sizeof(float)),
          "clock render");
    std::cout << "128 BPM, 24 PPQN, " << (div == 3 ? "1/16" : "1/8 triplet")
              << " preset recall at 127/512 samples identical PASS"
              << std::endl;
  }
}
