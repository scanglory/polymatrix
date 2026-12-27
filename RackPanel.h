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
      knobs[i].setBounds((i < 8 ? 1 + (i / 4) * 10 : i < 11 ? 1 : i < 14 ? 6 : 11) + (i % 8) * 116, 69 + (i / 8) * 126, 116, 88);
  }
  void paint(Graphics &g) override {
    Panel::Print p{*this, g};
    p.plate({0, 0, 940, 36});
    // One plate per effect: four macros, then tone, movement and output.
    p.plate({0, 42, 466, 118}, Panel::yellow);
    p.plate({474, 42, 466, 118});
    p.plate({0, 168, 350, 118}, Panel::blue);
    p.plate({358, 168, 340, 118}, Panel::purple);
    p.plate({706, 168, 234, 118});
    p.knobs(*this);
    p.text("PERFORMANCE", 122, 7, 190, 24);
    p.text("BASS ANCHOR", 684, 7, 118, 24);
    for (int i = 0; i < 16; i++)
      p.text(fxDials[i].label, knobs[i].getX(), knobs[i].getY() - 23, 116, 23);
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
    pulses.setBounds(20, 118, 195, 29);
    always.setBounds(20, 147, 195, 29);
    locked.setBounds(20, 176, 195, 29);
    clockIn.setBounds(12, 208, 211, 30);
    clockOut.setBounds(12, 245, 211, 30);
    for (int i = 0; i < 7; i++)
      menus[i].setBounds(20 + ((i + 1) / 2) * 235,
                         (i ? 57 : 46) + (i && !(i % 2) ? 79 : 0), 195, i ? 31 : 29);
  }
  void paint(Graphics &g) override {
    Panel::Print p{*this, g};
    const char *titles[] = {"MIXER", "FILTERS", "AMPLIFIERS", "STEREO DELAY"};
    const char *normals[] = {"Noise level",   "Mixer",         "Mixer or VCF 1",
                             "Filter path L", "Filter path R", "VCA 1",
                             "VCA 2"};
    const Colour tints[]{Panel::black, Panel::green, Panel::black, Panel::purple};
    for (int j = 0; j < 4; j++)
      p.plate({j * 235.f + (j ? 2.f : 0.f), 0, j == 3 ? 233.f : j ? 227.f : 229.f, j ? 195.f : 286.f}, tints[j]);
    p.plate({237, 203, 703, 83});
    for (int j = 0; j < 4; j++)
      p.title(titles[j], j * 235, j ? 5 : 1, 235, 26);
    for (int i = 0; i < 7; i++) {
      auto &m = menus[i];
      p.text(jackNames[i], m.getX(), m.getY() - (i ? 24 : 21), 195, i ? 23 : 21);
      p.note(String("Normally: ") + normals[i], m.getX(), m.getBottom() + (i ? 1 : 0), 195, i ? 19 : 17);
    }
    p.text("PANEL CC", 242, 212, 89, 26);
    p.text("MIDI OUT", 245, 249, 102, 26);
    p.rule(12, 95.5f, 217, 95.5f);
    p.text("CLOCK OUT", 0, 97, 235, 21);
  }
};
