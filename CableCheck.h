// The front panel, driven through the same mouse handlers and choices used live.
struct FrontCheck {
  Instrument synth;
  std::unique_ptr<Editor> window;
  AudioBuffer<float> audio{2, 256};
  MidiBuffer midi;
  FrontCheck() {
    synth.prepareToPlay(48000, 256);
    window = std::make_unique<Editor>(synth);
  }
  static void require(bool ok, int line = __builtin_LINE()) {
    if (!ok) throw std::runtime_error("front panel regression at line " + std::to_string(line));
  }
  InstrumentPanel &front() { return window->front; }
  PanelCables &cables() { return window->front.cables; }
  int find(const char *title) { return InstrumentPanel::find(title); }
  float plug(const char *title) { return front().raw(plugId(find(title) - outCount)); }
  MouseEvent mouse(Point<float> p, Point<float> from, int keys = ModifierKeys::leftButtonModifier, int clicks = 1) {
    return MouseEvent(Desktop::getInstance().getMainMouseSource(), p, ModifierKeys(keys), 1, 0, 0, 0, 0,
                      &cables(), &cables(), Time(), from, Time(), clicks, p != from);
  }
  void drag(Point<float> a, Point<float> b, int keys = 0) {
    keys |= ModifierKeys::leftButtonModifier;
    cables().mouseDown(mouse(a, a, keys));
    for (int i = 1; i <= 8; ++i) cables().mouseDrag(mouse(a + (b - a) * (i / 8.f), a, keys));
    cables().mouseUp(mouse(b, a, keys));
  }
  void drag(const char *a, const char *b, int keys = 0) { drag(PanelCables::place(find(a)), PanelCables::place(find(b)), keys); }
  void block() {
    audio.clear();
    midi.clear();
    synth.processBlock(audio, midi);
    front().refresh();
  }
};
void checkCableHands() {
  FrontCheck t;
  auto &c = t.cables();
  auto &f = t.front();
  auto require = [](bool ok, int line = __builtin_LINE()) { FrontCheck::require(ok, line); };
  // Every socket can be grabbed: no knob, switch or lamp covers its centre.
  for (int n = 0; n < PanelCables::nodeCount; ++n) {
    const auto at = PanelCables::place(n);
    require(!f.controlAt(at) && c.nodeAt(at) == n);
    for (int m = 0; m < PanelCables::nodeCount; ++m) require(c.fit(n, m) == c.fit(m, n));
  }
  t.drag("LFO triangle out", "Filter cutoff 1 in");
  require(c.count() == 1 && t.plug("Filter cutoff 1 in") == t.find("LFO triangle out") + 1);
  // Moving either end keeps one cable.
  t.drag("Filter cutoff 1 in", "Filter cutoff 2 in");
  require(c.count() == 1 && !t.plug("Filter cutoff 1 in") && t.plug("Filter cutoff 2 in"));
  t.drag("LFO triangle out", "LFO square out");
  require(c.count() == 1 && t.plug("Filter cutoff 2 in") == t.find("LFO square out") + 1);
  // Alt-drag starts another cable from a used output.
  t.drag("LFO square out", "Delay mix in", ModifierKeys::altModifier);
  require(c.count() == 2 && t.plug("Filter cutoff 2 in") == t.plug("Delay mix in"));
  // An input holds one cable. The newcomer replaces it.
  t.drag("Modulation wave out", "Delay mix in");
  require(c.count() == 2 && t.plug("Delay mix in") == t.find("Modulation wave out") + 1);
  // Two outputs never join, and the attempt changes nothing.
  t.drag("Oscillator 1 wave out", "Oscillator 2 wave out");
  require(c.count() == 2 && c.fixed < 0);
  // Dropped in open space, a cable is unplugged. Undo brings it back whole.
  f.commit();
  const auto steps = f.past.size();
  t.drag(PanelCables::place(t.find("Delay mix in")), {1900, 960});
  f.commit();
  require(c.count() == 1 && f.past.size() == steps + 1);
  f.replay(false);
  require(c.count() == 2 && t.plug("Delay mix in"));
  f.replay(true);
  require(c.count() == 1);
  // Moving a plug is one undo step, though it changes two sockets.
  t.drag("Filter cutoff 2 in", "Filter cutoff 1 in");
  f.commit();
  f.replay(false);
  require(!t.plug("Filter cutoff 1 in") && t.plug("Filter cutoff 2 in"));
  // Click one socket, then another. Escape puts a held cable away.
  const auto from = PanelCables::place(t.find("Modulation noise out")), to = PanelCables::place(t.find("Mixer noise in"));
  auto click = [&](Point<float> at) { c.mouseDown(t.mouse(at, at)); c.mouseUp(t.mouse(at, at)); };
  click(from);
  require(c.fixed == t.find("Modulation noise out"));
  require(c.key(KeyPress(KeyPress::escapeKey)) && c.fixed < 0 && !t.plug("Mixer noise in"));
  click(from);
  click(to);
  require(t.plug("Mixer noise in") && c.fixed < 0);
  c.mouseDoubleClick(t.mouse(to, to, ModifierKeys::leftButtonModifier, 2));
  require(!t.plug("Mixer noise in"));
  // A mult passes one source on, and refuses a second.
  c.unplugAll();
  require(c.count() == 0);
  t.drag("Modulation S/H out", "Mult 1 socket 1");
  t.drag("Mult 1 socket 2", "Mult 2 socket 1");
  t.drag("Mult 2 socket 3", "Filter cutoff 1 in");
  require(c.count() == 3 && c.driver(t.find("Mult 2 socket 4")) == t.find("Modulation S/H out"));
  t.drag("LFO square out", "Mult 1 socket 3");
  require(c.count() == 3);
  // A cable between mults carries the signal whichever way it was plugged in,
  // and what the panel shows is what the engine plays.
  c.unplugAll();
  t.drag("Modulation S/H out", "Mult 1 socket 1");
  t.drag("Mult 2 socket 1", "Mult 1 socket 2");
  t.drag("Mult 2 socket 2", "Filter cutoff 1 in");
  const int sampleHold = t.find("Modulation S/H out"), cutoff = t.find("Filter cutoff 1 in") - outCount;
  require(c.driver(t.find("Mult 2 socket 1")) == sampleHold && t.synth.patched().origin(cutoff) == sampleHold + 1);
  t.drag("LFO square out", "Mult 2 socket 3");
  require(c.count() == 3 && t.synth.patched().origin(cutoff) == sampleHold + 1);
  // The joining cable can move along its mult, and a socket holds one plug.
  t.drag("Mult 1 socket 2", "Mult 1 socket 4");
  require(c.count() == 3 && !c.occupied(t.find("Mult 1 socket 2")) && t.synth.patched().origin(cutoff) == sampleHold + 1);
  t.drag("Delay mix in", "Mult 2 socket 2");
  require(c.count() == 3 && !t.plug("Delay mix in"));
  // Undo with a plug under the finger empties the hand.
  c.unplugAll();
  f.commit();
  t.drag("Modulation S/H out", "Filter cutoff 1 in");
  f.commit();
  const auto seat = PanelCables::place(t.find("Filter cutoff 1 in"));
  for (bool lifted : {false, true}) {
    c.mouseDown(t.mouse(seat, seat));
    if (lifted) c.mouseDrag(t.mouse(seat.translated(80, 40), seat));
    f.replay(false);
    f.refresh();
    c.mouseDrag(t.mouse(seat.translated(200, 90), seat));
    require(c.fixed < 0 && c.count() == 0);
    c.mouseUp(t.mouse(PanelCables::place(t.find("Filter cutoff 2 in")), seat));
    require(c.fixed < 0 && c.count() == 0);
    f.replay(true);
    f.refresh();
    require(c.count() == 1);
  }
  // The settings page's attenuator menus are cables too.
  c.unplugAll();
  for (int row = 0; row < 3; ++row) {
    auto &menu = t.window->cvPanel.menus[2 + 4 * row];
    menu.setSelectedId(ControlVoltage::ampEG + 1, sendNotificationSync);
    f.refresh();
    const auto socket = "Attenuator " + std::to_string(row + 1) + " input";
    require(c.count() == 1 && c.cables[0].from == t.find("Amplitude envelope out") && c.cables[0].to == t.find(socket.c_str()));
    c.unplug(0);
    require(c.count() == 0 && menu.getSelectedId() == 1);
  }
  std::cout << "74 sockets: drag, move, copy, replace, unplug, click, undo, mults and attenuator menus PASS" << std::endl;
}
void checkLaptopKeys() {
  auto require = [](bool ok, int line = __builtin_LINE()) { FrontCheck::require(ok, line); };
  struct Host {
    FrontCheck t;
    Component holder;
    Host() {
      holder.setSize(t.window->getWidth(), t.window->getHeight());
      holder.addAndMakeVisible(*t.window);
      holder.addToDesktop(0); // Never made visible.
    }
    ~Host() { holder.removeFromDesktop(); }
    bool takes(const KeyPress &k) { return holder.getPeer()->handleKeyPress(k); }
  };
  const KeyPress undo('z', ModifierKeys::commandModifier, 0);
  {
    Host h;
    auto &c = h.t.cables();
    // Transport, shortcuts and letter-played notes stay with the host.
    for (int code : {int('a'), int('k'), int('z'), KeyPress::spaceKey, KeyPress::tabKey, KeyPress::returnKey, KeyPress::escapeKey,
                     KeyPress::backspaceKey, KeyPress::deleteKey, KeyPress::leftKey, KeyPress::upKey})
      require(!h.takes(KeyPress(code)));
    require(!h.takes(undo) && !h.takes(KeyPress('s', ModifierKeys::commandModifier, 0)));
    // Delete takes out a chosen cable, and undo brings it back.
    h.t.drag("LFO triangle out", "Filter cutoff 1 in");
    h.t.front().commit();
    c.selected = 0;
    require(h.takes(KeyPress(KeyPress::deleteKey)) && c.count() == 0);
    h.t.front().commit();
    require(h.takes(undo) && c.count() == 1);
    require(!h.takes(KeyPress(KeyPress::deleteKey)));
  }
  AudioProcessor::setTypeOfNextNewPlugin(AudioProcessor::wrapperType_Standalone);
  auto alone = std::make_unique<Host>();
  AudioProcessor::setTypeOfNextNewPlugin(AudioProcessor::wrapperType_Undefined);
  require(alone->takes(KeyPress('a')) && !alone->takes(KeyPress(KeyPress::spaceKey)));
  // Notes from the host press the drawn keys, even ones shorter than a frame.
  FrontCheck t;
  auto &keys = t.window->keys;
  auto send = [&](std::initializer_list<MidiMessage> list) {
    t.audio.clear();
    t.midi.clear();
    for (auto &m : list) t.midi.addEvent(m, 0);
    t.synth.processBlock(t.audio, t.midi);
    t.window->timerCallback();
  };
  auto look = [&](int note) {
    const auto image = keys.createComponentSnapshot(keys.getRectangleForKey(note).toNearestInt());
    MemoryOutputStream out;
    PNGImageFormat().writeImageToStream(image, out);
    return out.getMemoryBlock();
  };
  for (int note : {60, 61}) {
    send({});
    const auto up = look(note);
    send({MidiMessage::noteOn(3, note, .7f)});
    require(look(note) != up);
    send({});
    require(look(note) != up);
    send({MidiMessage::noteOff(3, note)});
    require(look(note) == up);
    // Overlapping notes keep the key down until the last one ends.
    for (int second : {1, 2}) {
      send({MidiMessage::noteOn(1, note, .7f), MidiMessage::noteOn(second, note, .7f)});
      send({MidiMessage::noteOff(second, note)});
      send({MidiMessage::noteOff(5, note)});
      require(look(note) != up);
      send({MidiMessage::noteOff(1, note)});
      require(look(note) == up);
    }
    send({MidiMessage::noteOn(1, note, .7f), MidiMessage::noteOff(1, note)});
    require(look(note) != up);
    send({MidiMessage::noteOn(1, note, .7f)});
    send({MidiMessage::allNotesOff(1)});
    send({});
    require(look(note) == up);
  }
  std::cout << "Laptop keys stay with the host, host notes press the drawn keys PASS" << std::endl;
}
// Each input must change the sound when a suitable cable reaches it.
void checkCableSound() {
  auto render = [](const std::vector<std::pair<const char *, const char *>> &wires, const InstrumentPanel::Idea *idea, float seconds) {
    FrontCheck t;
    auto &f = t.front();
    for (auto [id, v] : std::initializer_list<std::pair<const char *, float>>{
             {"noise", .4f}, {"wet", .5f}, {"feedback", .4f}, {"wave", 4}, {"cutoff", 900}, {"res", .4f}, {"envDepth", 1.5f},
             {"mainHz", 6}, {"auxRate", 5}, {"cutAmt", 1}, {"pitchAmt", 60}, {"link", 0}, {"tapBpm", 240}, {"arpOn", 1},
             {"voices", 0}, {"wheelMin", 1}})
      f.set(id, v);
    for (int row = 0; row < 3; ++row) f.set(cvId(5 + 4 * row), .6f);
    if (idea) f.apply(*idea);
    for (auto &[a, b] : wires) FrontCheck::require(f.cables.join(t.find(a), t.find(b)));
    std::vector<float> out;
    t.window->state.noteOn(1, 57, .8f);
    t.window->state.noteOn(1, 64, .8f);
    for (int i = 0; i < int(seconds * 48000 / 256); ++i) {
      t.audio.clear();
      t.midi.clear();
      t.synth.processBlock(t.audio, t.midi);
      for (int ch = 0; ch < 2; ++ch)
        out.insert(out.end(), t.audio.getReadPointer(ch), t.audio.getReadPointer(ch) + 256);
    }
    for (float v : out)
      if (!std::isfinite(v) || std::abs(v) > 8) throw std::runtime_error("a cable made the output unstable");
    return out;
  };
  auto differs = [](const std::vector<float> &a, const std::vector<float> &b) {
    double d = 0, e = 0;
    for (size_t i = 0; i < a.size(); ++i) { d += std::pow(a[i] - b[i], 2); e += a[i] * a[i]; }
    return std::sqrt(d / std::max(e, 1.e-9));
  };
  auto partner = [](const InSocket &in) {
    return in.feeds == Feeds::mixer ? "Modulation noise out"
         : in.suits & sounds && in.feeds != Feeds::attenuator ? "Oscillator 4 wave out"
         : in.suits == pulses ? "LFO square out" : "LFO triangle out";
  };
  std::map<String, std::vector<float>> plain;
  std::vector<std::string> silent;
  for (auto &in : inSockets) {
    // Attenuator sockets are heard through the attenuator's own output.
    std::vector<std::pair<const char *, const char *>> base;
    static const char *const rows[]{"Attenuator 1 output", "Attenuator 2 output", "Attenuator 3 output"},
        *const feeds[]{"Attenuator 1 input", "Attenuator 2 input", "Attenuator 3 input"};
    if (in.feeds == Feeds::attenuator || in.feeds == Feeds::attenuatorControl) base = {{rows[in.index], "Filter cutoff 1 in"}};
    if (in.feeds == Feeds::attenuatorControl) base.push_back({"Amplitude envelope out", feeds[in.index]});
    if (in.feeds == Feeds::control && in.index == ControlVoltage::auxRate) base = {{"LFO triangle out", "Filter cutoff 1 in"}};
    auto wired = base;
    const bool ownLfo = in.feeds == Feeds::control && in.index == ControlVoltage::auxRate;
    wired.push_back({ownLfo ? "Modulation wave out" : partner(in), in.title});
    String key;
    for (auto &w : base) key << w.first << w.second;
    if (!plain.count(key)) plain[key] = render(base, nullptr, .8f);
    if (differs(plain[key], render(wired, nullptr, .8f)) < .02) silent.push_back(in.title);
  }
  if (!silent.empty()) {
    std::string all;
    for (auto &s : silent) all += s + "; ";
    throw std::runtime_error("cables with no effect: " + all);
  }
  std::cout << inCount << " input sockets change the sound when a cable is plugged in PASS" << std::endl;
  const auto dry = render({}, nullptr, 1.6f);
  for (auto &idea : InstrumentPanel::ideas()) {
    const auto wet = render({}, &idea, 1.6f);
    float peak = 0;
    for (float v : wet) peak = std::max(peak, std::abs(v));
    if (peak < .01f || differs(dry, wet) < .1) throw std::runtime_error(std::string("patch idea is not heard: ") + idea.name);
  }
  std::cout << InstrumentPanel::ideas().size() << " ready-made patches are audible and stable PASS" << std::endl;
}
void checkInstrumentPanel() {
  FrontCheck t;
  auto &ui = *t.window;
  auto &f = t.front();
  auto require = [](bool ok, int line = __builtin_LINE()) { FrontCheck::require(ok, line); };
  auto &synth = t.synth;
  for (int note = 36; note <= 84; ++note) {
    const auto area = ui.keys.getRectangleForKey(note).getSmallestIntegerContainer();
    auto picture = [&] {
      auto image = ui.keys.createComponentSnapshot(area.withTrimmedTop(area.getHeight() * 3 / 4), true, .5f);
      std::vector<uint32> pixels;
      for (int y = 0; y < image.getHeight(); y += 2)
        for (int x = 0; x < image.getWidth(); x += 2) pixels.push_back(image.getPixelAt(x, y).getARGB());
      return pixels;
    };
    const auto rest = picture();
    ui.state.noteOn(1, note, .75f);
    if (picture() == rest) throw std::runtime_error("No depression for note " + std::to_string(note));
    ui.state.noteOff(1, note, 0);
    require(picture() == rest);
  }
  // Cast shadows must fade out inside their frame, or they show a cut edge.
  const auto &art = Panel::art();
  const std::tuple<const Image *, int, int> sheets[]{{&art.knob, 168, 168}, {&art.knobShadow, 256, 256}, {&art.selector, 320, 320},
                                                     {&art.jack, 168, 168}, {&art.toggle, 224, 224}, {&art.button, 160, 160},
                                                     {&art.slider, art.slider.getWidth(), art.slider.getHeight()}, {&art.plug, 288, 288}};
  for (auto [sheet, w, h] : sheets) {
    require(sheet->getWidth() % w == 0 && sheet->getHeight() % h == 0);
    for (int y = 0; y < sheet->getHeight(); ++y)
      for (int x = 0; x < sheet->getWidth(); ++x)
        if (x % w == 0 || x % w == w - 1 || y % h == 0 || y % h == h - 1) require(sheet->getPixelAt(x, y).getAlpha() < 3);
  }
  std::cout << "49 key presses and releases, uncut artwork shadows PASS" << std::endl;
  for (float end : {-480.f, 0.f, 480.f})
    for (float height : {-18.f, 24.f, 81.f})
      for (float sway : {-69.f, 0.f, 69.f}) {
        Path cable;
        PatchPanel::flex(cable, 0, 0, end, height, height * .5f, sway);
        Path::Iterator it(cable);
        require(it.next() && it.elementType == Path::Iterator::startNewSubPath);
        require(it.next() && it.elementType == Path::Iterator::cubicTo && it.x1 == 0 && it.y1 > 0);
        auto x = 2 * it.x3 - it.x2, y = 2 * it.y3 - it.y2;
        require(it.next() && it.elementType == Path::Iterator::cubicTo);
        require(it.x1 == x && it.y1 == y && it.x2 == end && it.y2 < height);
        require(it.x3 == end && it.y3 == height && !it.next());
      }
  std::cout << "27 cable positions, continuous tangent and sleeve alignment PASS" << std::endl;
  // A typed value lands on what the readout says, in its own units.
  auto typed = [&](Panel::Control &k, const char *text, const char *shown) {
    f.type(k, text);
    if (const auto got = k.getTextFromValue(k.getValue()); got != shown)
      throw std::runtime_error("typing " + std::string(text) + " gave " + got.toStdString());
  };
  typed(*f.cutoff, "2 khz", "2.00 kHz");
  typed(*f.cutoff, "300", "300 Hz");
  for (auto *k : f.knobs)
    if (k->getName() == "osc2Tune") typed(*k, "-5 semitones", "-5 semitones");
  f.multi->onClick();
  require(f.multi->lit && f.raw("trigger") == 1);
  ui.arpPanel.tapAt(1000);
  ui.arpPanel.tapAt(1500);
  f.refresh();
  require(f.tap->lit && f.raw("tapBpm") == 120);
  ui.arpPanel.host.onClick();
  f.set("division", 5);
  f.set("echoClock", 1);
  t.block();
  require(!f.tap->lit && (f.lastLights & 47) == 47);
  const auto start = Time::getMillisecondCounterHiRes();
  const auto ms = f.raw("timeMs"), offset = f.raw("offsetMs");
  f.delayTap->onClick();
  require(!f.raw("division") && !f.delayTap->lit && f.freeTime->isVisible());
  f.set("echoClock", 0);
  f.delayPress(start, 100);
  require(f.delayTap->lit && f.raw("echoClock") == 1 && f.raw("division") == 5);
  require(f.syncTime->isVisible() && !f.freeSpacing->isVisible());
  f.syncTime->setValue(3, sendNotificationSync);
  f.syncSpacing->setValue(1, sendNotificationSync);
  require(f.raw("division") == 3 && f.raw("echoLeft") == 4);
  f.syncTime->setValue(4, sendNotificationSync);
  require(f.raw("echoLeft") == 5 && f.syncSpacing->getValue() == 1);
  f.syncTime->setValue(3, sendNotificationSync);
  f.set("ember", 1);
  f.set("cross", 0);
  f.refresh();
  require(f.ping->lit);
  f.ping->onClick();
  require(!f.ping->lit && f.raw("cross") == 1);
  f.ping->onClick();
  require(f.ping->lit && f.raw("cross") == 2);
  f.delayPress(start, 800);
  require(f.armingTap && !f.tapped());
  f.delayPress(start + 10, 30);
  f.delayPress(start + 410, 30);
  require(!f.tapped() && f.tapStatus().contains("2 of 3"));
  f.delayPress(start + 810, 30);
  require(f.tapped() && !f.armingTap && f.raw("delayBpm") == 150);
  t.block();
  require(synth.clockMs == 200 && synth.leftMs == 300 && (f.lastLights & 48u) == 0);
  int red = 0, yellow = 0;
  for (int i = 0; i < 150; ++i) {
    const auto prev = f.lastLights;
    t.block();
    const auto rising = f.lastLights & ~prev;
    red += bool(rising & 8u);
    yellow += bool(rising & 64u);
  }
  require(red == 4 && yellow == 2);
  f.delayPress(start + 1700, 850);
  t.block();
  require(!f.tapped() && !f.raw("division") && !f.raw("delayTapActive"));
  require(f.freeTime->isVisible() && f.freeSpacing->isVisible() && !f.syncTime->isVisible());
  require(f.raw("timeMs") == ms && f.raw("offsetMs") == offset);
  f.set(clockRowId(4), 2);
  f.delayPress(start + 1800, 10);
  require(f.raw(clockRowId(4)) == 2 && f.raw("division") == 3);
  t.block();
  require(synth.clockMs == 0);
  f.set(clockRowId(4), 0);
  t.block();
  require(f.raw("echoClock") == 1 && synth.clockMs > 0);
  f.syncSpacing->setValue(0, sendNotificationSync);
  t.block();
  require(synth.leftMs == synth.clockMs && f.raw("echoLeft") == 3);
  std::cout << "Typed values, tap, trigger, 150 BPM lights, left 300 / right 200 ms, Ping Pong and utility source PASS" << std::endl;
}

// Native editor exercise, including the same socket mouse handlers used live.
void checkCableMove(bool frames) {
  auto require = [](bool ok) {
    if (!ok) throw std::runtime_error("cable move regression");
  };
  Instrument synth;
  Editor ui(synth);
  ui.studio.setToggleState(true, sendNotificationSync);
  checkInstrumentPanel();
  checkCableHands();
  checkLaptopKeys();
  auto &bay = ui.bay;
  for (int id=0; id<72; ++id) {
    const auto empty = bay.routeHelp(id);
    require(empty.contains(bay.src[id/12]) && empty.contains(bay.dst[id%12]));
    bay.values[id] = .5f;
    const auto positive = bay.routeHelp(id);
    bay.values[id] = -.5f;
    const auto negative = bay.routeHelp(id);
    bay.values[id] = 0;
    require(positive.contains("+50.0%") && negative.contains("-50.0%"));
    require(positive.fromFirstOccurrenceOf("\n",false,false) !=
            negative.fromFirstOccurrenceOf("\n",false,false));
  }
  std::cout << "72 patch routes with both polarities and unpatched previews PASS" << std::endl;
  bay.source = 2;
  bay.target = 5;
  bay.change(.38f);
  bay.source = 4;
  bay.target = 11;
  bay.change(.5f);
  bay.source = 0;
  bay.target = 2;
  bay.change(-.44f);
  bay.clearHistory();
  auto* jack = bay.jacks[8];
  auto start = jack->getBounds().getCentre().toFloat();
  const auto end = bay.jacks[14]->getBounds().getCentre().toFloat();
  auto event = [&](Point<float> p) {
    auto offset = jack->getPosition().toFloat();
    return MouseEvent(Desktop::getInstance().getMainMouseSource(),p-offset,
                      ModifierKeys(ModifierKeys::leftButtonModifier),1,0,0,0,0,
                      jack,jack,Time(),start-offset,Time(),1,p!=start);
  };
  auto dir = File::getCurrentWorkingDirectory().getChildFile("build/cable-frames");
  int count = 0;
  auto capture = [&] {
    if (!frames) return;
    dir.createDirectory();
    auto file = dir.getChildFile(String(count++).paddedLeft('0',3)+".png");
    auto stream = file.createOutputStream();
    require(stream != nullptr);
    stream->setPosition(0);
    stream->truncate();
    auto image = ui.createComponentSnapshot(ui.getLocalArea(&bay,bay.getLocalBounds()),true,1.5f);
    require(PNGImageFormat().writeImageToStream(image,*stream));
  };
  for (int i=0; i<18; ++i) capture();
  jack->mouseDown(event(start));
  for (int i=1; i<=48; ++i) {
    float t = i/48.f;
    auto point = start + (end-start)*(t*t*(3-2*t));
    point.y -= 54.f*std::sin(t*MathConstants<float>::pi);
    jack->mouseDrag(event(point));
    require(synth.depth(2)==-.44f && synth.depth(8)==0);
    capture();
  }
  jack->mouseUp(event(end));
  require(bay.swinging==8 && synth.depth(2)==0 && synth.depth(8)==-.44f && bay.past.size()==1);
  auto center = [&] { return bay.paths[8].getPointAlongPath(bay.paths[8].getLength()*.5f); };
  auto displaced = center();
  for (int i=0; i<54; ++i) {
    bay.settle(i/60.f);
    require(bay.hitCable(center())==8);
    capture();
  }
  require(bay.swinging==-1 && center().getDistanceFrom(displaced)>5);
  // Move the source end of the same cable, without changing the target.
  auto dragFrom = [&](int from, int to, bool animate) {
    jack = bay.jacks[from];
    start = jack->getBounds().getCentre().toFloat();
    auto landing = bay.jacks[to]->getBounds().getCentre().toFloat();
    jack->mouseDown(event(start));
    for (int i=1; i<=48; ++i) {
      float t = i/48.f;
      auto point = start + (landing-start)*(t*t*(3-2*t));
      point.y += 41.f*std::sin(t*MathConstants<float>::pi);
      jack->mouseDrag(event(point));
      if (animate) {
        require(synth.depth(8)==-.44f && synth.depth(44)==0);
        capture();
      }
    }
    jack->mouseUp(event(landing));
  };
  dragFrom(0,3,true);
  require(synth.depth(8)==0 && synth.depth(44)==-.44f && bay.past.size()==2);
  require(bay.seatedSource && bay.swinging==44 && bay.slot()==44);
  for (int i=0; i<72; ++i) {
    bay.settle(i/60.f);
    capture();
  }
  MemoryBlock state;
  synth.getStateInformation(state);
  auto restored = std::make_unique<Instrument>();
  restored->setStateInformation(state.getData(),int(state.getSize()));
  require(restored->depth(44)==-.44f && restored->depth(8)==0 && restored->depth(2)==0);
  bay.replay(false);
  require(synth.depth(44)==0 && synth.depth(8)==-.44f);
  bay.replay(true);
  require(synth.depth(44)==-.44f && synth.depth(8)==0);
  bay.replay(false);
  bay.replay(false);
  require(synth.depth(2)==-.44f && synth.depth(8)==0);
  bay.replay(true);
  require(synth.depth(2)==0 && synth.depth(8)==-.44f);
  for (int dest : {-1,8,5}) {
    bay.dragSource=0;
    bay.lifted=8;
    if (dest==5) {
      bay.target=5;
      bay.change(.7f);
    }
    bay.drop(dest);
    require(synth.depth(8)==-.44f && bay.lifted==-1);
  }
  require(synth.depth(5)==.7f && synth.depth(29)==.38f && synth.depth(59)==.5f);
  bay.source=1;
  require(bay.cableAt(5)==-1);
  bay.source=2;
  require(bay.cableAt(5)==29);
  // One source now drives both Drive and Res 1. With neither selected,
  // lifting it must leave both in place. A downward drag still adds a send.
  bay.target=7;
  require(bay.cableAt(0,true)==-1);
  dragFrom(0,1,false);
  require(synth.depth(5)==.7f && synth.depth(8)==-.44f && synth.depth(17)==0);
  dragFrom(0,13,false);
  require(synth.depth(7)==.25f && synth.depth(8)==-.44f && synth.depth(5)==.7f);
  bay.target=5;
  dragFrom(0,2,false);
  require(synth.depth(29)==.38f && synth.depth(5)==.7f);
  bay.target=8;
  dragFrom(0,1,false);
  require(synth.depth(20)==-.44f && synth.depth(8)==0 && synth.depth(5)==.7f && synth.depth(7)==.25f);
  bay.replay(false);
  require(synth.depth(8)==-.44f && synth.depth(20)==0);
  std::cout << "Source drag, signed depth, state restore, fan-out and occupied socket protection PASS" << std::endl;
  std::cout << "Cable drag, negative depth, moving hit test, settling, undo/redo, cancel and fan-in PASS" << std::endl;
}
