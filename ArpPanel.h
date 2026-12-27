#pragma once
const Mode arpMenus[] = {
    {"arpOrder", "Direction", {"Played order", "Forward / back", "Random"}, 0},
    {"arpOct", "Octaves", {"1 octave", "2 octaves", "3 octaves"}, 0},
    {"arpClock",
     "Division",
     {"Free", "1/32", "1/16 triplet", "1/16", "1/8 triplet", "1/8", "1/4"},
     3}};
constexpr double arpBeats[]{0, .125, 1. / 6, .25, 1. / 3, .5, 1};
inline StringArray patternNames() {
  StringArray names{"Arpeggio"};
  for (int i = 1; i <= 12; i++)
    names.add("Sequence " + String(i));
  return names;
}
const StringArray keyModes{"Middle C", "First note", "Independent"};
struct ArpPanel final : Component {
  SequenceBank &bank;
  ToggleButton hold{"Hold"}, repeat{"Repeat ends"};
  TextButton tap{"Tap"}, host{"Host"};
  PanelDial swing;
  std::unique_ptr<State::ButtonAttachment> holdBind, repeatBind;
  std::unique_ptr<State::SliderAttachment> swingBind;
  RangedAudioParameter *tapParam = nullptr;
  double lastTap = -1;
  std::array<double, 4> intervals{};
  int taps = 0;
  float shownTempo = -1;
  void setTempo(float bpm) {
    tapParam->beginChangeGesture();
    tapParam->setValueNotifyingHost(tapParam->convertTo0to1(bpm));
    tapParam->endChangeGesture();
    if (bpm > 0 && menus[2].getSelectedId() == 1)
      menus[2].setSelectedId(4, sendNotificationSync);
    repaint();
  }
  void setFollowing(bool active) {
    if (following == active) return;
    following = active;
    lastTap = -1;
    taps = 0;
    repaint();
  }
  void tapAt(double now) {
    if (following) return;
    double delta = now - lastTap;
    if (lastTap < 0 || delta > 2000 || delta < 200) {
      taps = 0;
      lastTap = now;
      return;
    }
    lastTap = now;
    intervals[taps++ % 4] = delta;
    double sum = 0;
    int n = std::min(4, taps);
    for (int i = 0; i < n; i++)
      sum += intervals[i];
    setTempo(float(60000. * n / sum));
  }
  ComboBox pattern, ratchet, keyMode;
  ToggleButton cvOnly{"CV only"}, resume{"Resume"}, queue{"Queue"},
      avoid{"No repeats"};
  int playing = -1;
  State::ButtonAttachment resumeLink, queueLink, avoidLink;
  std::unique_ptr<State::ComboBoxAttachment> keyLink;
  std::unique_ptr<State::ButtonAttachment> cvLink;
  TextButton record{"Record"}, rest{"Rest"}, tie{"Tie"}, back{"Back"},
      prev{"<"}, next{">"};
  std::unique_ptr<State::ComboBoxAttachment> patternBind;
  int slot = -1, page = 0, n = 0, head = -1;
  ToggleButton on{"Run"};
  std::array<ComboBox, 3> menus;
  PanelDial speed, gate;
  std::unique_ptr<State::ButtonAttachment> enable;
  std::array<std::unique_ptr<State::ComboBoxAttachment>, 3> choices;
  std::unique_ptr<State::SliderAttachment> rateBind, gateBind;
  int key = -1;
  bool following = false;
  float hz = 0;
  ~ArpPanel() override { bank.tieNext.store(-1); bank.recording.store(-1); }
  ArpPanel(State &s, SequenceBank &data)
      : bank(data), resumeLink(s, "resumeKeys", resume),
        queueLink(s, "queueChanges", queue), avoidLink(s, "avoidRepeats", avoid) {
    addChildComponent(resume);
    addChildComponent(queue);
    addChildComponent(avoid);
    resume.setTitle("Resume on the next step when a key is pressed");
    queue.setTitle("Finish the current cycle before switching sequences");
    avoid.setTitle("Avoid adjacent duplicate pitches in random sequences");
    addAndMakeVisible(pattern);
    addAndMakeVisible(cvOnly);
    cvOnly.setTitle("Disconnect local pattern notes. Keep CV, MIDI output and direct keys.");
    cvLink = std::make_unique<State::ButtonAttachment>(s, "arpCVOnly", cvOnly);
    addChildComponent(keyMode);
    keyMode.setTitle("Sequence keyboard control");
    keyMode.addItemList(keyModes, 1);
    keyLink = std::make_unique<State::ComboBoxAttachment>(s, "seqKeys", keyMode);
    addAndMakeVisible(hold);
    addAndMakeVisible(repeat);
    addAndMakeVisible(tap);
    addAndMakeVisible(host);
    tapParam = s.getParameter("tapBpm");
    tap.onClick = [this] { tapAt(Time::getMillisecondCounterHiRes()); };
    host.onClick = [this] {
      lastTap = -1;
      taps = 0;
      setTempo(0);
    };
    tap.setTitle("Tap quarter notes");
    host.setTitle("Use host tempo");
    holdBind = std::make_unique<State::ButtonAttachment>(s, "arpHold", hold);
    repeatBind =
        std::make_unique<State::ButtonAttachment>(s, "repeatEnds", repeat);
    pattern.addItemList(patternNames(), 1);
    pattern.setTitle("Pattern");
    patternBind =
        std::make_unique<State::ComboBoxAttachment>(s, "sequence", pattern);
    addAndMakeVisible(ratchet);
    ratchet.setTitle("Ratchets per recorded step");
    for (int i = 1; i <= 8; i++)
      ratchet.addItem(String(i) + " x", i);
    ratchet.setSelectedId(bank.repeats.load(), dontSendNotification);
    ratchet.onChange = [this] { bank.repeats.store(ratchet.getSelectedId()); };
    for (auto *b : {&record, &rest, &tie, &back, &prev, &next}) {
      addAndMakeVisible(b);
      b->setMouseClickGrabsKeyboardFocus(false);
    }
    record.onClick = [this] {
      if (slot < 0)
        return;
      bank.tieNext.store(-1);
      bank.recording.store(bank.recording.load() == slot ? -1 : slot);
      page = n / 8;
      update(key, hz);
    };
    rest.onClick = [this] { bank.tieNext.store(-1); append(0); };
    tie.setTooltip("Record — tie the next note. Shift-click to extend the last step.");
    tie.onClick = [this] {
      if (slot < 0 || !n || n >= 256) return;
      if (bank.recording.load() == slot && !ModifierKeys::getCurrentModifiers().isShiftDown()) {
        bank.tieNext.store(bank.tieNext.load() == slot ? -1 : slot);
        update(key, hz);
      } else
        extendStep();
    };
    back.onClick = [this] {
      if (slot >= 0 && n > 0) {
        bank.slots[slot].length.store(n - 1);
        page = std::max(0, n - 2) / 8;
        update(key, hz);
      }
    };
    prev.onClick = [this] {
      if (page > 0)
        --page;
      repaint();
    };
    next.onClick = [this] {
      if ((page + 1) * 8 < n)
        ++page;
      repaint();
    };
    prev.setTitle("Previous eight steps");
    next.setTitle("Next eight steps");
    back.setTitle("Remove last step");
    addAndMakeVisible(on);
    enable = std::make_unique<State::ButtonAttachment>(s, "arpOn", on);
    for (int i = 0; i < 3; i++) {
      auto &m = menus[i];
      auto &spec = arpMenus[i];
      m.setTitle(spec.name);
      m.addItemList(spec.items, 1);
      addAndMakeVisible(m);
      choices[i] = std::make_unique<State::ComboBoxAttachment>(s, spec.id, m);
    }
    for (auto *k : {&speed, &gate, &swing}) {
      addAndMakeVisible(k);
      k->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
      k->setTextBoxStyle(Slider::TextBoxBelow, false, 88, 22);
      k->setColour(Slider::rotarySliderFillColourId, gold);
    }
    swing.setTitle("Swing");
    swingBind = std::make_unique<State::SliderAttachment>(s, "swing", swing);
    swing.setDoubleClickReturnValue(true, 50);
    swing.setTextValueSuffix("%");
    swing.setNumDecimalPlacesToDisplay(0);
    speed.setTitle("Free rate");
    gate.setTitle("Gate length");
    rateBind = std::make_unique<State::SliderAttachment>(s, "arpRate", speed);
    gateBind = std::make_unique<State::SliderAttachment>(s, "arpGate", gate);
    speed.textFromValueFunction = [](double v) { return String(v, 2) + " Hz"; };
    gate.textFromValueFunction = [](double v) { return String(v, 0) + "%"; };
    gate.updateText();
    speed.updateText();
    slot = -2;
    update(-1, 8);
  }
  void extendStep() {
    if (slot < 0 || !n || n >= 256) return;
    bank.tieNext.store(-1);
    auto last = bank.slots[slot].data[n - 1].load();
    if (uint32_t(last))
      append((last & ~(255ULL << 32)) | (1ULL << 32) | Sequence::legato);
    else
      append(last);
  }
  void append(uint64_t value) {
    if (slot >= 0 && bank.slots[slot].append(value)) {
      page = n / 8;
      update(key, hz);
    }
  }
  void update(int note, float rate) {
    int selected = pattern.getSelectedId() - 2;
    if (selected != slot) {
      bank.tieNext.store(-1);
      bank.recording.store(-1);
      slot = selected;
      page = 0;
      menus[1].setVisible(slot < 0);
      for (auto *b : {&record, &rest, &tie, &back, &prev, &next})
        b->setVisible(slot >= 0);
      ratchet.setVisible(slot >= 0);
      keyMode.setVisible(slot >= 0);
      queue.setVisible(slot >= 0);
      resume.setVisible(slot >= 0);
      repaint();
    }
    if (slot >= 0) {
      int len = bank.slots[slot].length.load();
      int current = bank.playingSlot.load();
      if (playing != current) {
        playing = current;
        repaint();
      }
      int pos = playing == slot ? bank.playhead.load() : -1;
      resume.setEnabled(keyMode.getSelectedId() != 3);
      bool rec = bank.recording.load() == slot;
      if (rec && len != n)
        page = std::max(0, len - 1) / 8;
      if (n != len || head != pos || rec != record.getToggleState()) {
        n = len;
        head = pos;
        repaint();
      }
      page = std::min(page, std::max(0, n - 1) / 8);
      record.setToggleState(rec, dontSendNotification);
      record.setButtonText(rec ? "Stop" : "Record");
      record.setEnabled(n < 256 || rec);
      tie.setEnabled(n > 0 && n < 256);
      tie.setToggleState(rec ? bank.tieNext.load() == slot :
          pos >= 0 && pos < len && (bank.slots[slot].data[pos].load() &
                                    (Sequence::legato | Sequence::tie)), dontSendNotification);
      rest.setEnabled(n < 256);
      back.setEnabled(n > 0 && !rec);
      prev.setEnabled(page > 0);
      next.setEnabled((page + 1) * 8 < n);
    }
    bool free = !following && menus[2].getSelectedId() == 1;
    tap.setEnabled(!following);
    hold.setEnabled(bank.recording.load() < 0);
    bool randomSequence = slot >= 0 && menus[0].getSelectedId() == 3;
    avoid.setVisible(randomSequence);
    repeat.setVisible(!randomSequence);
    repeat.setEnabled(menus[0].getSelectedId() == 2);
    float bpm = tapParam->convertFrom0to1(tapParam->getValue());
    host.setEnabled(!following && bpm >= 30);
    if (shownTempo != bpm || speed.isVisible() != free) {
      shownTempo = bpm;
      repaint();
    }
    if (speed.isVisible() != free)
      speed.setVisible(free);
    if (key != note || hz != rate) {
      key = note;
      hz = rate;
      repaint();
    }
  }
  void resized() override {
    on.setBounds(20, 28, 88, 34);
    keyMode.setBounds(418, 244, 157, 32);
    cvOnly.setBounds(810, 244, 112, 32);
    pattern.setBounds(112, 28, 174, 34);
    ratchet.setBounds(496, 28, 93, 34);
    record.setBounds(320, 77, 91, 32);
    rest.setBounds(417, 77, 62, 32);
    tie.setBounds(485, 77, 60, 32);
    back.setBounds(551, 77, 68, 32);
    prev.setBounds(823, 77, 40, 32);
    next.setBounds(869, 77, 40, 32);
    for (int i = 0; i < 3; i++)
      menus[i].setBounds(298 + i * 198, 28, 182, 34);
    hold.setBounds(20, 72, 89, 31);
    repeat.setBounds(112, 72, 165, 31);
    avoid.setBounds(repeat.getBounds());
    resume.setBounds(588, 244, 109, 32);
    queue.setBounds(701, 244, 105, 32);
    speed.setBounds(10, 132, 96, 99);
    gate.setBounds(108, 132, 96, 99);
    swing.setBounds(206, 132, 96, 99);
    tap.setBounds(17, 245, 65, 30);
    host.setBounds(220, 245, 70, 30);
  }
  void paint(Graphics &g) override {
    Panel::Print p{*this, g};
    p.plate({0, 0, 940, 286});
    p.plate({8, 106, 298, 134}, Panel::yellow);
    p.knobs(*this);
    p.text("Pattern", 112, 5, 174, 22);
    for (int i = 0; i < 3; i++)
      p.text(i == 1 && slot >= 0 ? String("Ratchet") : String(arpMenus[i].name),
             298 + i * 198, 5, 182, 22);
    p.text("Rate", 10, 109, 96, 23);
    p.text("Gate", 108, 109, 96, 23);
    p.text("Swing", 206, 109, 96, 23);
    p.note(following ? (hz == 0 ? "Waiting for clock" : "External clock")
           : speed.isVisible()  ? "Free rate"
           : shownTempo >= 30 ? String(shownTempo, 1) + " BPM"
                              : "Host tempo",
           84, 249, 134, 22, 15);
    if (!speed.isVisible())
      p.title(following && hz == 0 ? String("-") : String(hz, 2) + " Hz", 10, 163, 96, 26);
    if (slot >= 0) {
      p.note(playing >= 0 && playing != slot && queue.getToggleState()
                 ? "Playing " + String(playing + 1) + ", next " + String(slot + 1)
                 : String(n) + " / 256 steps",
             622, 82, 198, 22, 15);
      for (int i = 0; i < 8; i++) {
        const int at = page * 8 + i, x = 320 + i * 74;
        const bool now = at == head;
        p.window({float(x), 119, 69, 119});
        const bool linked = at < n && (bank.slots[slot].data[at].load() & Sequence::legato);
        // The number strip lights as the step plays.
        g.setColour(now ? gold : Panel::white.withAlpha(at < n ? .16f : .06f));
        g.fillRect(float(x) + 1, 120.f, 67.f, 20.f);
        p.text(String(at + 1), x, 120, 69, 21, 18, Justification::centred,
               now ? Panel::black : Panel::white.withAlpha(at < n ? 1.f : .4f));
        if (linked) { // Tied into the next step.
          g.setColour(now ? Panel::black : mint);
          g.fillRect(x + 45.f, 129.f, 16.f, 2.5f);
        }
        if (at >= n)
          continue;
        auto word = bank.slots[slot].data[at].load();
        if (!word || word == Sequence::tie)
          p.text(word ? "Tie" : "Rest", x, 168, 69, 22, 20, Justification::centred, mint);
        else {
          for (int j = 0; j < 4; j++) {
            int stored = int((word >> (8 * j)) & 255);
            if (!stored)
              break;
            p.text(MidiMessage::getMidiNoteName(stored - 1, true, true, 3), x, 143 + 18 * j, 69, 19, 19);
          }
          int reps = int((word >> 32) & 255);
          if (reps > 1)
            p.text(String(reps) + " x", x, 216, 69, 20, 18, Justification::centred, gold);
        }
      }
      p.text("Keyboard", 313, 249, 100, 24);
      return;
    }
    p.window({321, 78, 600, 162});
    p.text(key >= 0 ? MidiMessage::getMidiNoteName(key, true, true, 3) : "Hold notes to play",
           334, 83, 574, 28, 25, Justification::centred, key >= 0 ? gold : Panel::white);
    // One octave of keys, lit by whatever the pattern is playing.
    const int white[]{0, 2, 4, 5, 7, 9, 11}, dark[]{1, 3, 6, 8, 10}, after[]{1, 2, 4, 5, 6};
    const float left = 341, wide = 80, up = 116;
    auto lit = [&](int pc) { return key >= 0 && key % 12 == pc; };
    for (int i = 0; i < 7; ++i) {
      const Rectangle<float> r(left + wide * i, up, wide - 2.5f, 114);
      g.setGradientFill(ColourGradient(lit(white[i]) ? gold : Colour(0xfff1efea), 0, up,
                                       lit(white[i]) ? gold.darker(.12f) : Colour(0xffd9d6cf), 0, r.getBottom(), false));
      Path shape;
      shape.addRoundedRectangle(r.getX(), r.getY(), r.getWidth(), r.getHeight(), 4, 4, false, false, true, true);
      g.fillPath(shape);
      p.text(MidiMessage::getMidiNoteName(60 + white[i], true, false, 3), int(r.getX()), 206, int(r.getWidth()), 20, 18,
             Justification::centred, Panel::black);
    }
    for (int i = 0; i < 5; ++i) {
      const auto r = Rectangle<float>(46, 72).withCentre({left + wide * after[i] - 1, up + 36});
      Path shape;
      shape.addRoundedRectangle(r.getX(), r.getY(), r.getWidth(), r.getHeight(), 4, 4, false, false, true, true);
      g.setColour(lit(dark[i]) ? gold : Colour(0xff19191b));
      g.fillPath(shape);
      g.setColour(Colours::white.withAlpha(.18f));
      g.fillRect(r.getX() + 5, r.getBottom() - 9, r.getWidth() - 10, 1.5f);
      p.text(MidiMessage::getMidiNoteName(60 + dark[i], true, false, 3), int(r.getX()), 160, 46, 20, 17,
             Justification::centred, lit(dark[i]) ? Panel::black : Panel::white);
    }
  }
};
