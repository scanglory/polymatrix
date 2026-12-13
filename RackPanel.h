#pragma once
StringArray anchorOptions() {
  StringArray opts;
  for (int hz : BassAnchor::frequencies)
    opts.add(hz ? String(hz) + " Hz" : String("Off"));
  return opts;
}
struct RackPanel final : Component {
  std::array<PanelDial, 16> knobs;
  ToggleButton power{"Rack on"}, deep{"Deep Tone"}, mixer{"Morph mixer"};
  State::ButtonAttachment deepLink, mixerLink;
  State::ButtonAttachment on;
  ComboBox anchor;
  std::unique_ptr<State::ComboBoxAttachment> anchorLink;
  std::vector<std::unique_ptr<State::SliderAttachment>> links;
  RackPanel(State &s) : deepLink(s,"deepTone",deep),
      mixerLink(s,"morphMixer",mixer), on(s, "fxOn", power) {
    addAndMakeVisible(mixer);
    mixer.setTooltip("Tone A to B blends mixer circuits. Two asymmetric sounds also blend taper, limits and knee. Works with the rack off.");
    addAndMakeVisible(deep);
    deep.setTooltip("Extend Tone A to B to the filter modes, both envelopes, tracking, oscillator levels and noise. Works with the rack off.");
    addAndMakeVisible(power);
    addAndMakeVisible(anchor);
    anchor.setTitle("Bass anchor");
    anchor.addItemList(anchorOptions(), 1);
    anchorLink =
        std::make_unique<State::ComboBoxAttachment>(s, "fxAnchor", anchor);
    for (int i = 0; i < 16; i++) {
      auto &k = knobs[i];
      auto d = fxDials[i];
      addAndMakeVisible(k);
      k.setTitle(d.label);
      k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
      k.setColour(Slider::rotarySliderFillColourId, i < 4    ? gold
                                                    : i < 8  ? coral
                                                    : i < 11 ? mint
                                                             : violet);
      k.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
      k.setColour(Slider::textBoxBackgroundColourId, base);
      k.setTextBoxStyle(Slider::TextBoxBelow, false, 90, 20);
      links.push_back(std::make_unique<State::SliderAttachment>(s, d.id, k));
      double scale = i == 8 || i == 9 || i == 10 || i == 15 ? 1 : 100;
      String suffix = i == 8              ? " Hz"
                      : i == 9 || i == 15 ? " dB"
                      : i == 10           ? ""
                                          : "%";
      k.textFromValueFunction = [scale, suffix, i](double x) {
        return String(scale * x, i == 8 ? 0 : i == 10 ? 2 : 1) + suffix;
      };
      k.valueFromTextFunction = [scale](String s) {
        return s.getDoubleValue() / scale;
      };
      k.setDoubleClickReturnValue(true, d.initial);
      k.updateText();
    }
  }
  void resized() override {
    deep.setBounds(322, 3, 134, 30);
    mixer.setBounds(493, 3, 169, 30);
    power.setBounds(9, 3, 106, 30);
    anchor.setBounds(806, 3, 121, 29);
    for (int i = 0; i < 16; i++)
      knobs[i].setBounds(6 + (i % 8) * 116, 57 + (i / 8) * 124, 116, 99);
  }
  void paint(Graphics &g) override {
    faceplate(g, {0, 0, 940, 286});
    g.setFont(FontOptions(14, Font::bold));
    g.setColour(gold);
    g.drawText("PERFORMANCE", 122, 3, 208, 30, Justification::centred);
    g.setColour(mint);
    g.drawText("BASS ANCHOR", 674, 3, 124, 30, Justification::centred);
    g.setColour(base);
    g.fillRect(469, 9, 2, 145);
    g.fillRect(353, 165, 2, 112);
    for (int i = 0; i < 16; i++) {
      auto &k = knobs[i];
      g.setColour(i < 4 ? gold : ink);
      g.drawText(fxDials[i].label, k.getX(), k.getY() - 23, 116, 22,
                 Justification::centred);
    }
  }
};
const char *const jackNames[] = {"Noise input",  "VCF 1 input", "VCF 2 input",
                                 "VCA 1 input",  "VCA 2 input", "Delay 1 input",
                                 "Delay 2 input"};
String jackId(int i) { return "jackIn" + String(i); }
StringArray jackOptions(int i) {
  StringArray list{"Normal", "Silent", "External L", "External R",
                   "Osc 1",  "Osc 2",  "Osc 3",      "Osc 4"};
  if (i > 0)
    list.add("Mixer");
  if (i >= 2)
    list.add("VCF 1");
  if (i >= 3)
    list.add("VCF 2");
  return list;
}
inline StringArray outputRates() {
  auto rates = pulseOptionsList();
  rates.remove(0);
  return rates;
}
StringArray sendChannels() {
  StringArray result;
  for (int i=1;i<=16;++i)
    result.add("Channel "+String(i));
  return result;
}
const StringArray sendPanelModes{"Send off", "Send 7 bit", "Send 14 bit"};
const StringArray readPanelModes{"Read off", "Read 7 bit", "Read 14 bit"};
const StringArray midiClockInModes{"MIDI in - Off", "MIDI in - Clock", "MIDI in - Clock + Run"};
const StringArray midiClockOutModes{"MIDI out - Off", "MIDI out - Clock", "MIDI out - Clock + Run"};
struct JackPanel final : Component {
  ComboBox sendPanel, readPanel, clockIn, clockOut;
  ComboBox send;
  ToggleButton receivePC{"Receive programs"}, sendPC{"Send programs"};
  State::ButtonAttachment receiveLink, programLink;
  ToggleButton notes{"Send keys"}, steps{"Send arp / seq"}, wheels{"Send wheels"};
  State::ButtonAttachment notesLink, stepsLink, wheelsLink;
  ComboBox pulses;
  ToggleButton always{"Always send"}, locked{"Lock keys to grid"};
  State::ButtonAttachment alwaysLink, lockLink;
  std::array<ComboBox, 7> menus;
  std::vector<std::unique_ptr<State::ComboBoxAttachment>> links;
  JackPanel(State &s)
      : receiveLink(s, "receiveProgram", receivePC),
        programLink(s, "sendProgram", sendPC),
        notesLink(s, "sendKeys", notes), stepsLink(s, "sendPattern", steps),
        wheelsLink(s, "sendWheels", wheels),
        alwaysLink(s, "clockAlways", always), lockLink(s, "keyGrid", locked) {
    addAndMakeVisible(clockIn);
    addAndMakeVisible(clockOut);
    clockIn.setTitle("MIDI clock input");
    clockOut.setTitle("MIDI clock output");
    clockIn.addItemList(midiClockInModes, 1);
    clockOut.addItemList(midiClockOutModes, 1);
    links.push_back(std::make_unique<State::ComboBoxAttachment>(s, "midiClockIn", clockIn));
    links.push_back(std::make_unique<State::ComboBoxAttachment>(s, "midiClockOut", clockOut));
    addAndMakeVisible(sendPanel);
    addAndMakeVisible(readPanel);
    sendPanel.setTitle("Send mapped panel controls as MIDI CC");
    readPanel.setTitle("Read panel knobs and switches from MIDI CC");
    sendPanel.addItemList(sendPanelModes, 1);
    readPanel.addItemList(readPanelModes, 1);
    links.push_back(std::make_unique<State::ComboBoxAttachment>(s,"sendPanel",sendPanel));
    links.push_back(std::make_unique<State::ComboBoxAttachment>(s,"readPanel",readPanel));
    addAndMakeVisible(receivePC);
    addAndMakeVisible(sendPC);
    receivePC.setTitle("Select saved sequences from host programs");
    sendPC.setTitle("Send a program change when a saved sequence becomes active");
    addAndMakeVisible(send);
    send.addItemList(sendChannels(), 1);
    send.setTitle("MIDI output channel");
    links.push_back(std::make_unique<State::ComboBoxAttachment>(s, "sendChannel", send));
    addAndMakeVisible(notes);
    addAndMakeVisible(steps);
    addAndMakeVisible(wheels);
    wheels.setTitle("Send pitch bend and mod wheel to MIDI output");
    addAndMakeVisible(pulses);
    pulses.addItemList(outputRates(), 1);
    pulses.setTitle("Clock output pulses per quarter note");
    links.push_back(std::make_unique<State::ComboBoxAttachment>(s, "outputPPQN", pulses));
    addAndMakeVisible(always);
    always.setTitle("Send clock even when patterns are stopped");
    addAndMakeVisible(locked);
    locked.setTitle("Wait for the next internal step instead of restarting the clock");
    for (int i = 0; i < 7; i++) {
      auto &m = menus[i];
      addAndMakeVisible(m);
      m.setTitle(jackNames[i]);
      m.addItemList(jackOptions(i), 1);
      links.push_back(
          std::make_unique<State::ComboBoxAttachment>(s, jackId(i), m));
    }
  }
  void resized() override {
    sendPanel.setBounds(332, 209, 128, 30);
    readPanel.setBounds(467, 209, 128, 30);
    receivePC.setBounds(603, 209, 172, 30);
    sendPC.setBounds(777, 209, 156, 30);
    send.setBounds(352, 246, 155, 30);
    notes.setBounds(522, 246, 115, 30);
    steps.setBounds(643, 246, 147, 30);
    wheels.setBounds(793, 246, 140, 30);
    pulses.setBounds(20, 116, 195, 30);
    always.setBounds(20, 147, 195, 29);
    locked.setBounds(20, 176, 195, 29);
    clockIn.setBounds(12, 208, 211, 30);
    clockOut.setBounds(12, 245, 211, 30);
    for (int i = 0; i < 7; i++)
      menus[i].setBounds(20 + ((i + 1) / 2) * 235,
                         (i ? 57 : 52) + (i && !(i % 2) ? 79 : 0), 195, i ? 31 : 30);
  }
  void paint(Graphics &g) override {
    const char *titles[] = {"MIXER", "FILTERS", "AMPLIFIERS", "STEREO DELAY"};
    const char *normals[] = {"Noise level",   "Mixer",         "Mixer or VCF 1",
                             "Filter path L", "Filter path R", "VCA 1",
                             "VCA 2"};
    for (int j = 0; j < 4; j++) {
      faceplate(g, {j * 235.f + 2, 0, 231, j ? 197.f : 286.f});
      g.setColour(j == 0 ? gold : j == 1 ? mint : j == 2 ? coral : violet);
      g.setFont(FontOptions(15, Font::bold));
      g.drawText(titles[j], j * 235, j ? 5 : 2, 235, 25, Justification::centred);
    }
    for (int i = 0; i < 7; i++) {
      auto &m = menus[i];
      g.setColour(ink);
      g.setFont(FontOptions(15, Font::bold));
      g.drawText(jackNames[i], m.getX(), m.getY() - (i ? 25 : 26), 195, 23,
                 Justification::centred);
      g.setColour(ink.withAlpha(.78f));
      g.setFont(FontOptions(14));
      g.drawText(String("Normal: ") + normals[i], m.getX(), m.getBottom() + (i ? 1 : 0),
                 195, 20, Justification::centred);
    }
    g.setColour(gold);
    g.setFont(FontOptions(14, Font::bold));
    faceplate(g, {237, 201, 701, 85});
    g.setColour(gold);
    g.setFont(FontOptions(14, Font::bold));
    g.drawText("PANEL CC", 242, 209, 89, 30,
               Justification::centred);
    g.drawText("MIDI OUT", 245, 246, 102, 30, Justification::centred);
    g.drawText("CLOCK OUT", 0, 99, 235, 17, Justification::centred);
  }
};
