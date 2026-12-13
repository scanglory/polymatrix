#pragma once
inline void midiSyncCheck(AudioPluginFormatManager &manager,
                          const PluginDescription &desc) {
  struct Capture : MidiInputCallback {
    std::atomic<int> starts{0}, stops{0}, ticks{0};
    void handleIncomingMidiMessage(MidiInput *, const MidiMessage &m) override {
      if (m.isMidiClock())
        ++ticks;
      if (m.isMidiStart())
        ++starts;
      if (m.isMidiStop())
        ++stops;
    }
    void report() {
      std::cout << "Starts " << starts << " ticks " << ticks << " stops "
                << stops << std::endl;
    }
  } captured;
  auto pump = [](double seconds) {
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, seconds, false);
  };
  auto old = MidiOutput::getAvailableDevices();
  String error;
  auto p = manager.createPluginInstance(desc, 48000, 240, error);
  check(p != nullptr, "sync plugin");
  p->prepareToPlay(48000, 240);
  MemoryBlock preset;
  check(File::getCurrentWorkingDirectory()
                .getChildFile("build/independent/Trace.vstpreset")
                .loadFileAsData(preset) &&
            p->getVST3Client()->setPreset(preset),
        "Trace import");
  auto set = [&](String name, float value) {
    for (auto *x : p->getParameters())
      if (x->getName(64) == name) {
        x->setValueNotifyingHost(value);
        return;
      }
    throw std::runtime_error(name.toStdString());
  };
  set("Send arp / seq", 1);
  set("Arpeggiator", 0);
  set("MIDI clock input", 1);
  set("MIDI clock output", 1);
  pump(.45);
  std::unique_ptr<MidiOutput> source;
  std::unique_ptr<MidiInput> sink;
  String prefix;
  for (auto device : MidiOutput::getAvailableDevices())
    if (!old.contains(device) && device.name.startsWith("Bentriarch Clock ") &&
        device.name.endsWith(" In")) {
      check(!source, "ambiguous clock ports");
      source = MidiOutput::openDevice(device.identifier);
      prefix = device.name.dropLastCharacters(3);
    }
  check(source != nullptr, "missing input port");
  for (auto device : MidiInput::getAvailableDevices())
    if (device.name == prefix + " Out")
      sink = MidiInput::openDevice(device.identifier, &captured);
  check(sink != nullptr, "missing output port");
  sink->start();
  AudioBuffer<float> audio(2, 240);
  MidiBuffer midi;
  std::vector<int> notes;
  auto blocks = [&](int n) {
    while (n--) {
      audio.clear();
      midi.clear();
      p->processBlock(audio, midi);
      for (auto event : midi)
        if (event.getMessage().isNoteOn())
          notes.push_back(event.getMessage().getNoteNumber());
      Thread::sleep(5);
    }
  };
  auto send = [&](int byte) {
    source->sendMessageNow(MidiMessage(byte));
    blocks(4);
  };
  blocks(3);
  send(0xfa);
  check(notes.empty(), "Start must wait for F8");
  for (int i = 0; i < 7; ++i)
    send(0xf8);
  send(0xfc);
  captured.report();
  check(notes == std::vector<int>{48, 55}, "six pulses per sixteenth");
  check(captured.starts == 1 && captured.stops == 1 && captured.ticks == 7,
        "Start F8 Stop output");
  send(0xf8);
  check(notes.size() == 2, "stop ignored");
  send(0xfa);
  send(0xf8);
  send(0xfc);
  check(notes == std::vector<int>{48, 55, 48}, "start resets sequence");
  set("MIDI clock input", .5f);
  set("MIDI clock output", .5f);
  blocks(5);
  send(0xfa);
  send(0xf8);
  check(notes.size() == 3, "clock-only obeyed start");
  set("Arpeggiator", 1);
  send(0xfc);
  for (int i = 0; i < 12; ++i)
    send(0xf8);
  captured.report();
  check(notes.size() >= 4 && notes[3] == 48, "clock-only obeyed stop");
  check(captured.starts == 2 && captured.stops == 2 && captured.ticks > 8,
        "clock only transmit");
  source.reset();
  pump(.05);
  set("MIDI clock input", 0);
  set("Arpeggiator", 0);
  blocks(4);
  int before = captured.ticks.load();
  set("Arpeggiator", 1);
  blocks(200);
  pump(.05);
  captured.report();
  check(captured.ticks - before == 24, "24 PPQN internal clock at 60 BPM");
  p->setNonRealtime(true);
  blocks(20);
  check(captured.ticks - before == 24, "offline output");
  sink->stop();
  sink.reset();
  set("MIDI clock output", 0);
  blocks(5);
  auto countPorts = [&] {
    int n = 0;
    for (bool src : {true, false})
      for (ItemCount i = 0;
           i < (src ? MIDIGetNumberOfSources() : MIDIGetNumberOfDestinations());
           ++i) {
        auto endpoint = src ? MIDIGetSource(i) : MIDIGetDestination(i);
        CFStringRef str = nullptr;
        if (!MIDIObjectGetStringProperty(endpoint, kMIDIPropertyName, &str) &&
            str) {
          if (String::fromCFString(str).startsWith(prefix))
            ++n;
          CFRelease(str);
        }
      }
    return n;
  };
  for (int i = 0; i < 30 && countPorts(); ++i)
    pump(.05);
  std::cout << "CoreMIDI remaining ports " << countPorts() << std::endl;
  check(countPorts() == 0, "CoreMIDI port leaked");
  pump(.5);
  for (auto d : MidiInput::getAvailableDevices())
    check(d.name != prefix + " Out", "output leaked");
  for (auto d : MidiOutput::getAvailableDevices())
    check(d.name != prefix + " In", "input leaked");
  p->releaseResources();
  std::cout << "Virtual MIDI input and output, transport restart, clock only, "
               "internal 24 PPQN, offline and port cleanup PASS"
            << std::endl;
}

// Two live passes of the same 128 BPM clock. Drop the bass for beat four.
inline void midiSyncBeat(AudioPluginFormatManager &manager,
                         const PluginDescription &desc) {
  auto root = File::getCurrentWorkingDirectory().getChildFile("build");
  MemoryBlock preset;
  check(root.getChildFile("independent/Underpass.vstpreset")
            .loadFileAsData(preset),
        "Underpass import");
  for (int mode : {1, 2}) {
    auto old = MidiOutput::getAvailableDevices();
    String error;
    auto p = manager.createPluginInstance(desc, 48000, 240, error);
    check(p != nullptr, "beat instance");
    p->prepareToPlay(48000, 240);
    check(p->getVST3Client()->setPreset(preset), "Underpass");
    for (auto *x : p->getParameters()) {
      if (x->getName(64) == "MIDI clock input")
        x->setValueNotifyingHost(.5f * mode);
      if (x->getName(64) == "Send arp / seq")
        x->setValueNotifyingHost(1);
    }
    AudioBuffer<float> audio(2, 240);
    MidiBuffer midi;
    audio.clear();
    p->processBlock(audio, midi);
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, .4, false);
    std::unique_ptr<MidiOutput> source;
    for (auto d : MidiOutput::getAvailableDevices())
      if (!old.contains(d) && d.name.startsWith("Bentriarch Clock ") &&
          d.name.endsWith(" In")) {
        check(!source, "ambiguous beat port");
        source = MidiOutput::openDevice(d.identifier);
      }
    check(source != nullptr, "beat clock input");
    std::vector<float> samples(360000);
    std::vector<int> notes;
    int clock = 0;
    auto now = [] { return Time::getMillisecondCounterHiRes(); };
    double start = now() + 10;
    for (int pos = 0; pos < 180000; pos += 240) {
      while (clock < 192 && clock * 937.5 < pos + 240) {
        auto t = start + clock * 937.5 / 48.;
        std::this_thread::sleep_for(
            std::chrono::duration<double, std::milli>(t - now()));
        if (clock == 0 || clock == 96)
          source->sendMessageNow(MidiMessage::midiStart());
        if (clock == 72)
          source->sendMessageNow(MidiMessage::midiStop());
        source->sendMessageNow(MidiMessage::midiClock());
        ++clock;
      }
      std::this_thread::sleep_for(std::chrono::duration<double, std::milli>(
          start + (pos + 240) / 48. - now()));
      audio.clear();
      midi.clear();
      p->processBlock(audio, midi);
      for (auto event : midi)
        if (event.getMessage().isNoteOn())
          notes.push_back(pos + event.samplePosition);
      for (int i = 0; i < 240; ++i)
        for (int ch = 0; ch < 2; ++ch)
          samples[(pos + i) * 2 + ch] = audio.getSample(ch, i);
    }
    source.reset();
    p->releaseResources();
    std::cout << "Clock mode " << mode << " onset frames";
    for (int n : notes)
      std::cout << " " << n;
    std::cout << std::endl;
    check(clock == 192 && !notes.empty() && notes.front() < 1000, "downbeat");
    bool drop = std::none_of(notes.begin(), notes.end(),
                             [](int n) { return n > 68000 && n < 89000; });
    check(drop == (mode == 2), "transport break");
    check(std::any_of(notes.begin(), notes.end(),
                      [](int n) { return std::abs(n - 90000) < 1000; }),
          "restart downbeat");
    check(root.getChildFile("Run-" + String(mode) + ".f32")
              .replaceWithData(samples.data(), samples.size() * sizeof(float)),
          "clock audio");
  }
}
