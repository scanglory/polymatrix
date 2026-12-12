// Compiled only by PluginCheck, alongside the native processor and editor.
void checkSequenceEditor() {
  auto require = [](bool ok) {
    if (!ok)
      throw std::runtime_error("sequence regression");
  };
  Instrument processor;
  processor.prepareToPlay(48000, 512);
  Editor editor(processor);
  editor.cvButton.setToggleState(true, sendNotificationSync);
  auto &routes = editor.cvPanel;
  routes.page.setToggleState(true, sendNotificationSync);
  require(routes.signal[0].isVisible() && !routes.menus[0].isVisible());
  routes.signal[0].setSelectedId(2, sendNotificationSync);
  routes.signal[4].setSelectedId(ControlVoltage::sampleHold + 1,
                                 sendNotificationSync);
  routes.signal[6].setSelectedId(ControlVoltage::cut1 + 1,
                                 sendNotificationSync);
  routes.amount[3].setValue(.47, sendNotificationSync);
  {
    auto image = editor.createComponentSnapshot(editor.getLocalBounds());
    auto stream = File::getCurrentWorkingDirectory()
                      .getChildFile("build/Routes.png")
                      .createOutputStream();
    require(stream != nullptr);
    stream->setPosition(0);
    stream->truncate();
    require(PNGImageFormat().writeImageToStream(image, *stream));
  }
  routes.page.setToggleState(false, sendNotificationSync);
  require(!routes.signal[0].isVisible() && routes.menus[0].isVisible());
  editor.arpButton.setToggleState(true, sendNotificationSync);
  auto &panel = editor.arpPanel;
  panel.tapAt(1000);
  panel.tapAt(1500);
  auto bpm = [&] {
    return panel.tapParam->convertFrom0to1(panel.tapParam->getValue());
  };
  require(std::abs(bpm() - 120) < .1);
  panel.host.onClick();
  require(bpm() < 30);
  struct SwingTrace {
    float velocity = 0;
    int sample = 0;
    std::vector<int> times, notes;
    void on(int key) {
      times.push_back(sample);
      notes.push_back(key);
    }
    void off(int) {}
  } swingTrace;
  Arpeggiator arp;
  arp.stepHz = 10;
  arp.swing = .66;
  arp.order = 1;
  arp.repeatEnds = false;
  arp.enable(swingTrace, true);
  for (int key : {60, 64, 67})
    arp.press(swingTrace, key, 1);
  for (; swingTrace.sample < 600; ++swingTrace.sample)
    arp.tick(swingTrace, 1000);
  require(swingTrace.times == std::vector<int>{0, 132, 200, 332, 400, 532});
  require(swingTrace.notes == std::vector<int>{60, 64, 67, 64, 60, 64});
  AudioBuffer<float> b(2, 512);
  MidiBuffer messages;
  auto render = [&] {
    b.clear();
    processor.processBlock(b, messages);
  };
  auto press = [&](int key) {
    messages.addEvent(MidiMessage::noteOn(1, key, .85f), 0);
  };
  auto play = [&](std::initializer_list<int> keys) {
    for (int key : keys) {
      press(key);
      messages.addEvent(MidiMessage::noteOff(1, key), 160);
    }
    render();
    panel.update(-1, 8);
  };
  for (int i = 0; i < 12; i++) {
    panel.pattern.setSelectedId(i + 2, sendNotificationSync);
    panel.update(-1, 8);
    panel.record.onClick();
    play({48 + i, 55 + i, 60 + i, 64 + i});
    panel.tie.onClick();
    panel.rest.onClick();
    panel.ratchet.setSelectedId(3, sendNotificationSync);
    play({60 + i});
    panel.ratchet.setSelectedId(1, sendNotificationSync);
    play({55 + i});
    play({60 + i});
    panel.rest.onClick();
    play({67 + i});
    panel.record.onClick();
    require(((processor.sequences.slots[i].data[0].load() >> 41) & 127) == 108);
    require(processor.sequences.slots[i].length.load() == 8);
  }
  panel.on.setToggleState(true, sendNotificationSync);
  press(60);
  render();
  require(processor.engine->arp.sounding == 75);
  panel.update(75, 8);
  auto image = editor.createComponentSnapshot(editor.getLocalBounds());
  auto stream = File::getCurrentWorkingDirectory()
                    .getChildFile("build/Sequence.png")
                    .createOutputStream();
  require(stream != nullptr);
  stream->setPosition(0);
  stream->truncate();
  require(PNGImageFormat().writeImageToStream(image, *stream));
  messages.addEvent(MidiMessage::noteOff(1, 60), 0);
  render();
  panel.record.onClick();
  for (int i = 8; i < 256; i++)
    play({59, 66, 71, 75});
  require(processor.sequences.slots[11].length.load() == 256 &&
          processor.sequences.recording.load() == -1);
  MemoryBlock saved;
  processor.getStateInformation(saved);
  Instrument recall;
  recall.setStateInformation(saved.getData(), int(saved.getSize()));
  for (int i = 0; i < 12; i++) {
    auto &a = processor.sequences.slots[i], &c = recall.sequences.slots[i];
    require(a.length.load() == c.length.load());
    for (int j = 0; j < a.length.load(); j++)
      require(a.data[j].load() == c.data[j].load());
  }
  // Trace one gate per 100 samples independently of audio envelope tails.
  struct Trace {
    float velocity = 0;
    int frame = 0;
    std::vector<std::pair<int, int>> attacks;
    int firstRelease = -1;
    void on(int n) { attacks.emplace_back(frame, n); }
    void off(int) {
      if (firstRelease < 0)
        firstRelease = frame;
    }
  } trace;
  Arpeggiator a;
  a.bank = &recall.sequences;
  a.stepHz = 10;
  a.gate = .5;
  a.configure(trace, 0, true);
  a.press(trace, 60, .9f);
  for (; trace.frame < 400; trace.frame++) {
    if (trace.frame == 225)
      a.press(trace, 62, .9f);
    a.tick(trace, 1000);
  }
  require(trace.firstRelease == 150 && trace.attacks.size() == 7 &&
          trace.attacks[4] == std::pair{300, 62} &&
          trace.attacks[5].first == 334 && trace.attacks[6].first == 367);
}

void checkSoundStrip() {
  Instrument processor;
  processor.prepareToPlay(48000, 512);
  Editor editor(processor);
  auto &strip = editor.strip;
  auto require = [](bool ok) {
    if (!ok)
      throw std::runtime_error("sound selector regression");
  };
  auto &seq = processor.sequences.slots[3];
  seq.append(62);
  for (int i = 1; i <= int(strip.bank.size()); i++) {
    strip.selector.setSelectedId(i, sendNotificationSync);
    require(strip.identify() == i - 1 && seq.length.load() == 1 &&
            seq.data[0].load() == 62);
  }
  strip.copy.onClick();
  auto baseline = strip.snapshot();
  strip.b.onClick();
  auto *cut = processor.state.getParameter("cutoff");
  cut->setValueNotifyingHost(.625f);
  strip.refresh();
  require(strip.identify() < 0 && strip.selector.getText().endsWith("*"));
  auto edited = strip.snapshot();
  strip.a.onClick();
  require(strip.snapshot() == baseline);
  strip.b.onClick();
  require(strip.snapshot() == edited);
  strip.prev.onClick();
  require(strip.identify() == int(strip.bank.size()) - 2);
  strip.next.onClick();
  strip.next.onClick();
  require(strip.identify() == 0);
}
