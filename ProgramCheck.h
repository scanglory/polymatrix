#pragma once
inline void programCheck(AudioPluginFormatManager &manager,
                         const PluginDescription &desc) {
  MemoryBlock preset;
  check(File::getCurrentWorkingDirectory()
            .getChildFile("build/independent/Trace.vstpreset")
            .loadFileAsData(preset),
        "Trace");
  for (int block : {127, 512}) {
    String error;
    auto p = manager.createPluginInstance(desc, 48000, block, error);
    check(p && p->getNumPrograms() == 13, "host program list");
    p->prepareToPlay(48000, block);
    auto set = [&](String name, float value) {
      for (auto *x : p->getParameters())
        if (x->getName(64) == name) {
          x->setValueNotifyingHost(value);
          return;
        }
      throw std::runtime_error(name.toStdString());
    };
    check(p->getVST3Client()->setPreset(preset), "Trace import");
    set("Send program changes", 1);
    set("MIDI output channel", 8.f / 15);
    set("Send arp / seq", 1);
    AudioBuffer<float> audio(2, block);
    MidiBuffer midi;
    using Event = std::array<int, 3>;
    int inputPC = -1;
    auto run = [&] {
      audio.clear();
      midi.clear();
      if (inputPC >= 0) {
        midi.addEvent(MidiMessage::programChange(2, inputPC), 43);
        inputPC = -1;
      }
      p->processBlock(audio, midi);
      std::vector<Event> events;
      for (auto event : midi) {
        auto m = event.getMessage();
        check(m.getChannel() == 9, "program channel");
        if (m.isNoteOff())
          continue;
        check(m.isProgramChange() || m.isNoteOn(), "program event");
        events.push_back({event.samplePosition, m.isProgramChange() ? 192 : 144,
                          m.isProgramChange() ? m.getProgramChangeNumber()
                                              : m.getNoteNumber()});
      }
      return events;
    };
    auto expect = [&](std::vector<Event> expected, const char *label) {
      auto got = run();
      if (got != expected) {
        std::cerr << label << " got";
        for (auto [n, t, k] : got)
          std::cerr << " (" << n << "," << t << "," << k << ")";
        std::cerr << std::endl;
      }
      check(got == expected, label);
    };
    expect({{0, 144, 48}}, "preset silent PC");
    p->setCurrentProgram(1);
    expect({{0, 144, 72}}, "host selects slot two without echo");
    p->setCurrentProgram(0);
    expect({{0, 144, 48}}, "host selects slot one");
    set("Receive program changes", 0);
    p->setCurrentProgram(1);
    expect({}, "receive off");
    set("Pattern", 2.f / 12);
    expect({{0, 192, 1}, {0, 144, 72}}, "manual select sends before note");
    set("Receive program changes", 1);
    p->setCurrentProgram(10);
    expect({}, "empty slot");
    set("Queue sequence changes", 1);
    set("Pattern", 3.f / 12);
    bool switched = false;
    for (int n = block * 2; n < 50000 && !switched; n += block) {
      auto got = run();
      for (auto [at, t, k] : got) {
        if (t == 192) {
          check(k == 2 && std::abs(n + at - 48000) <= 1 && got.size() == 2 &&
                    got.front()[1] == 192 && got.back() == Event{at, 144, 48},
                "queued PC and note");
          switched = true;
        }
      }
    }
    check(switched, "queued PC missing");
    set("Send program changes", 0);
    set("Queue sequence changes", 0);
    set("Pattern", 2.f / 12);
    expect({{0, 144, 72}}, "send off");
    set("Send program changes", 1);
    inputPC = 0;
    expect({{43, 144, 48}}, "VST3 incoming program byte");
    MemoryBlock saved;
    p->getStateInformation(saved);
    set("Pattern", 2.f / 12);
    expect({{0, 192, 1}, {0, 144, 72}}, "switch after raw input");
    p->setStateInformation(saved.getData(), int(saved.getSize()));
    expect({{0, 144, 48}}, "restore without echo");
    std::cout << block
              << " frames VST3 raw program at sample 43 and state recall PASS"
              << std::endl;
    std::cout << block
              << " frames host programs, receive/send filters, no echo, queued "
                 "PC before note PASS"
              << std::endl;
  }
}
