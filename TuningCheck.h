#pragma once
inline void tuningCheck(AudioPluginFormatManager &manager,
                        const PluginDescription &desc) {
  auto dir = File::getCurrentWorkingDirectory().getChildFile("build/tuning");
  check(dir.createDirectory().wasOk(), "tuning folder");
  MemoryBlock trace;
  check(dir.getSiblingFile("independent/Trace.vstpreset").loadFileAsData(trace),
        "Trace preset");
  for (int rate : {44100, 48000, 96000})
    for (int block : {127, 512}) {
      String error;
      auto p = manager.createPluginInstance(desc, rate, block, error);
      check(bool(p), "MTS instance");
      p->prepareToPlay(rate, block);
      check(p->getVST3Client()->setPreset(trace), "Trace load");
      auto set = [&](String name, float value) {
        for (auto *x : p->getParameters())
          if (x->getName(64) == name) {
            x->setValueNotifyingHost(value);
            return;
          }
        throw std::runtime_error(name.toStdString());
      };
      set("Arpeggiator", 0);
      set("Tuning table", 1.f / 32);
      MidiBuffer midi;
      AudioBuffer<float> audio(2, block);
      auto run = [&] {
        audio.clear();
        p->processBlock(audio, midi);
        check(midi.isEmpty(), "tuning echo");
      };
      auto measure = [&](double note) {
        std::vector<double> crossings;
        float last = 0;
        for (int n = 0; n < rate * .32; n += block) {
          run();
          for (int i = 0; i < block; i++) {
            auto x = audio.getSample(0, i);
            if (n + i > rate * .1 && x >= 0 && last < 0)
              crossings.push_back(n + i - x / (x - last));
            last = x;
          }
        }
        check(crossings.size() > 60, "tuning signal");
        double hz = (crossings.size() - 1) * rate /
                    (crossings.back() - crossings.front());
        double cents = 1200 * std::log2(hz / 440.);
        if (std::abs(cents - note) > 1)
          std::cerr << "expected " << note << " cents, observed " << cents
                    << " at " << hz << " Hz" << std::endl;
        check(std::abs(cents - note) < 1, "pitch error");
        return hz;
      };
      midi.addEvent(MidiMessage::noteOn(1, 69, uint8_t(110)), 0);
      run();
      measure(0);
      uint8_t msg[] = {240, 127, 127, 8, 2, 1, 1, 69, 69, 64, 0, 247};
      midi.addEvent(msg, sizeof(msg), 31);
      run();
      double raised = measure(50);
      MemoryBlock snapshot;
      p->getStateInformation(snapshot);
      set("Tuning table", 0);
      measure(0);
      p->setStateInformation(snapshot.getData(), int(snapshot.getSize()));
      measure(50);
      for (auto [cc, val] :
           {std::pair{101, 0}, std::pair{100, 3}, std::pair{6, 0}}) {
        midi.addEvent(MidiMessage::controllerEvent(1, cc, val), 5);
        run();
      }
      measure(0);
      midi.addEvent(MidiMessage::controllerEvent(1, 6, 1), 3);
      run();
      measure(50);
      std::cout << rate << " / " << block << " A4 held retune " << raised
                << " Hz, table 0, recall and RPN 3 PASS" << std::endl;
      if (rate == 48000 && block == 127) {
        auto bytes = p->getVST3Client()->getPreset();
        check(dir.getChildFile("Probe.vstpreset")
                  .replaceWithData(bytes.getData(), bytes.getSize()),
              "probe export");
      }
    }
}
