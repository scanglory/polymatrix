#pragma once
inline void midiOutCheck(AudioPluginFormatManager &manager,
                         const PluginDescription &desc) {
  auto set = [](auto &p, String name, float value) {
    for (auto *x : p->getParameters())
      if (x->getName(64) == name) {
        x->setValueNotifyingHost(value);
        return;
      }
    throw std::runtime_error(name.toStdString());
  };
  using Row = std::array<int, 4>;
  for (int sr : {44100, 48000, 96000}) {
    std::vector<Row> prior;
    MemoryBlock saved;
    for (int block : {127, 512}) {
      auto create = [&]() {
        String error;
        auto p = manager.createPluginInstance(desc, sr, block, error);
        check(p && p->producesMidi(), "VST3 event output");
        p->setRateAndBufferSizeDetails(sr, block);
        p->prepareToPlay(sr, block);
        return p;
      };
      auto p = create(), q = create();
      AudioBuffer<float> audio(2, block);
      MidiBuffer m;
      auto run = [&]() {
        audio.clear();
        p->processBlock(audio, m);
        std::vector<Row> rows;
        for (auto event : m) {
          auto v = event.getMessage();
          check(v.isNoteOnOrOff() && event.samplePosition >= 0 &&
                    event.samplePosition < block,
                "output event");
          rows.push_back({event.samplePosition, v.getChannel(),
                          v.getNoteNumber(),
                          v.isNoteOn() ? int(v.getVelocity()) : 0});
        }
        m.clear();
        return rows;
      };
      auto strike = [&](int pos, int ch = 1) {
        m.addEvent(MidiMessage::noteOn(ch, 48, uint8_t(87)), pos);
      };
      strike(2);
      m.addEvent(MidiMessage::noteOff(1, 48), 7);
      check(run().empty(), "default MIDI output off");
      set(p, "Send keys", 1);
      set(p, "MIDI output channel", 1);
      strike(8);
      strike(13, 4);
      m.addEvent(MidiMessage::noteOff(1, 48), 19);
      m.addEvent(MidiMessage::noteOff(4, 48), 33);
      check(run() == std::vector<Row>{{8, 16, 48, 87},
                                      {13, 16, 48, 0},
                                      {13, 16, 48, 87},
                                      {33, 16, 48, 0}},
            "key overlap");
      strike(21);
      check(run() == std::vector<Row>{{21, 16, 48, 87}}, "key start");
      set(p, "MIDI output channel", 0);
      check(run() == std::vector<Row>{{0, 16, 48, 0}}, "release old channel");
      m.addEvent(MidiMessage::noteOff(1, 48), 2);
      check(run().empty(), "stray release");
      set(p, "Send arp / seq", 1);
      set(p, "Arpeggiator", 1);
      strike(9);
      check(run() ==
                std::vector<Row>{{9, 1, 48, 87}, {9, 1, 48, 0}, {9, 1, 48, 87}},
            "shared attack");
      set(p, "Send keys", 0);
      check(run().empty(), "shared ownership");
      set(p, "Send arp / seq", 0);
      check(run() == std::vector<Row>{{0, 1, 48, 0}}, "disable pattern");
      p = create();
      if (!saved.getSize()) {
        set(p, "Send arp / seq", 1);
        set(p, "MIDI output channel", 6.f / 15);
        set(p, "Pattern CV only", 1);
        set(p, "Arpeggiator", 1);
        set(p, "Division", 0);
        set(p, "Arp rate", (8.f - .25f) / 29.75f);
        p->getStateInformation(saved);
      } else
        p->setStateInformation(saved.getData(), int(saved.getSize()));
      std::vector<Row> rows;
      float peak = 0;
      for (int n = 0; n < sr; n += block) {
        if (!n)
          strike(37);
        if (n <= sr / 2 && n + block > sr / 2)
          m.addEvent(MidiMessage::noteOff(1, 48), sr / 2 - n);
        audio.clear();
        p->processBlock(audio, m);
        for (auto event : m) {
          auto v = event.getMessage();
          rows.push_back({n + event.samplePosition, v.getChannel(),
                          v.getNoteNumber(),
                          v.isNoteOn() ? int(v.getVelocity()) : 0});
        }
        q->processBlock(audio, m);
        check(m.isEmpty(), "receiver echoed MIDI");
        peak = std::max(peak, audio.getMagnitude(0, block));
      }
      check(peak > .001f && rows.size() == 8, "routed arp");
      for (int i = 0; i < 8; ++i) {
        auto [pos, ch, key, velocity] = rows[i];
        check(ch == 7 && key == 48 && velocity == (i % 2 ? 0 : 87) &&
                  std::abs(pos - 37 - (i / 2 + .6 * (i % 2)) * sr / 8.) < 2,
              "timing or note");
      }
      check(prior.empty() || prior == rows, "block dependent MIDI");
      prior = rows;
      std::cout << sr << " / " << block
                << " key overlap, reroute, shared pitch, arp, "
                   "receiver audio PASS\n";
    }
  }
  for (String name : {"Underpass", "Afterglow"}) {
    auto path = File::getCurrentWorkingDirectory().getChildFile(
        "build/independent/" + name + ".vstpreset");
    MemoryBlock preset;
    check(path.loadFileAsData(preset), "sequence file");
    String previous;
    for (int block : {127, 512}) {
      String err;
      auto p = manager.createPluginInstance(desc, 48000, block, err);
      check(p != nullptr, "sequence sender");
      p->prepareToPlay(48000, block);
      check(p->getVST3Client()->setPreset(preset), "sequence load");
      set(p, "Send arp / seq", 1);
      int end = name == "Underpass" ? 180000 : 90000;
      AudioBuffer<float> x(2, block);
      MidiBuffer m;
      String csv;
      int count = 0, active = -1;
      for (int n = 0; n < end; n += block) {
        x.clear();
        m.clear();
        p->processBlock(x, m);
        if (name == "Afterglow")
          check(x.getMagnitude(0, block) < 1.e-6f, "local sequence leaked");
        for (auto event : m) {
          if (n + event.samplePosition >= end)
            break;
          auto msg = event.getMessage();
          int key = msg.getNoteNumber();
          if (msg.isNoteOn()) {
            check(active == -1, "missing release");
            active = key;
            ++count;
          } else {
            check(msg.isNoteOff() && active == key, "unmatched release");
            active = -1;
          }
          csv << n + event.samplePosition << "," << key << ","
              << (msg.isNoteOn() ? int(msg.getVelocity()) : 0) << "\n";
        }
      }
      check(active == -1 && count == (name == "Underpass" ? 8 : 17),
            "sequence ties/rests/ratchets");
      check(previous.isEmpty() || previous == csv, "sequence output mismatch");
      previous = csv;
      std::cout << name << " / " << block << " " << count
                << " balanced notes PASS\n";
    }
    check(path.getSiblingFile(name + "-out.csv").replaceWithText(previous),
          "capture");
  }
}
