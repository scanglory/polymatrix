#pragma once
constexpr Detail mixDials[] = {
    {"pitchVar", "Pitch variance", 0, 40, 0, 1},
    {"pitchWander", "Oscillator drift", 0, 12, 0, 1},
    {"tuneSpan", "Tune span", 0, 24, 12, 1},
    {"noiseHP", "Noise high pass", 0, 12000, 0, .28f},
    {"instrument", "Instrument level", 0, 1, 0, 1}};
const StringArray unisonOptions{"Use Flow allocation", "Paired",
                                "Paired + update", "Paired + recall",
                                "Update + recall"};
struct MixPanel final : Component {
  ComboBox model, unison;
  ToggleButton noiseOut{"Apply HP to Noise Out and S/H"};
  ToggleButton offset{"Offset square & pulse"};
  ToggleButton expand{"Expand synced range to 24 st"};
  State::ComboBoxAttachment modelLink;
  std::unique_ptr<State::ComboBoxAttachment> unisonLink;
  State::ButtonAttachment expandLink, offsetLink, noiseLink;
  Slider gateHold;
  std::array<Slider, 5> dials;
  std::vector<std::unique_ptr<State::SliderAttachment>> links;
  std::atomic<float> *drive;
  float shown = 1;
  static ComboBox &fill(ComboBox &box) {
    box.addItemList({"Symmetric", "Asymmetric"}, 1);
    box.setTitle("Mixer curve");
    return box;
  }
  MixPanel(State &s)
      : modelLink(s, "mixerCurve", fill(model)),
        expandLink(s, "syncExpand", expand),
        offsetLink(s, "offsetPulses", offset),
        noiseLink(s, "filterNoiseOut", noiseOut),
        drive(s.getRawParameterValue("drive")) {
    addAndMakeVisible(noiseOut);
    addAndMakeVisible(model);
    addAndMakeVisible(offset);
    addAndMakeVisible(gateHold);
    gateHold.setTitle("Mixer gate hold");
    gateHold.setSliderStyle(Slider::LinearHorizontal);
    gateHold.setTextBoxStyle(Slider::TextBoxRight, false, 69, 22);
    gateHold.setColour(Slider::textBoxOutlineColourId,
                       Colours::transparentBlack);
    gateHold.setColour(Slider::textBoxBackgroundColourId, base);
    gateHold.setColour(Slider::trackColourId, mint);
    links.push_back(
        std::make_unique<State::SliderAttachment>(s, "gateHold", gateHold));
    gateHold.setTextValueSuffix(" ms");
    gateHold.setNumDecimalPlacesToDisplay(0);
    gateHold.setDoubleClickReturnValue(true, 0);
    unison.setTitle("Paraphonic unison");
    unison.addItemList(unisonOptions, 1);
    addAndMakeVisible(unison);
    unisonLink =
        std::make_unique<State::ComboBoxAttachment>(s, "unison", unison);
    addAndMakeVisible(expand);
    model.onChange = [this] { repaint(); };
    shown = drive->load();
    for (int i = 0; i < 5; i++) {
      auto &k = dials[i];
      auto d = mixDials[i];
      addAndMakeVisible(k);
      k.setTitle(d.label);
      k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
      k.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
      k.setColour(Slider::textBoxBackgroundColourId, base);
      k.setColour(Slider::rotarySliderFillColourId, i < 3    ? violet
                                                    : i == 3 ? coral
                                                             : mint);
      k.setTextBoxStyle(Slider::TextBoxBelow, false, 92, 22);
      links.push_back(std::make_unique<State::SliderAttachment>(s, d.id, k));
      k.setDoubleClickReturnValue(true, d.initial);
      k.textFromValueFunction = [i](double v) {
        if (i == 3 && v < .5)
          return String("Off");
        return String(v * (i == 4 ? 100 : 1), i <= 1 ? 1 : 0) +
               (i < 2    ? " ct"
                : i == 2 ? " st"
                : i == 3 ? " Hz"
                         : "%");
      };
      k.valueFromTextFunction = [i](const String &t) {
        return t.getDoubleValue() / (i == 4 ? 100. : 1.);
      };
      k.updateText();
    }
  }
  void refresh() {
    if (shown != drive->load()) {
      shown = drive->load();
      repaint(0, 0, 270, 286);
    }
  }
  void resized() override {
    offset.setBounds(24, 244, 220, 32);
    model.setBounds(27, 40, 210, 34);
    noiseOut.setBounds(675, 180, 256, 28);
    gateHold.setBounds(680, 241, 244, 31);
    for (int i = 0; i < 5; i++)
      dials[i].setBounds((i < 3 ? 279 + 125 * i : 670 + 130 * (i - 3)), i < 3 ? 79 : 62, 124,
                         i < 3 ? 126 : 114);
    expand.setBounds(334, 204, 282, 34);
    unison.setBounds(396, 242, 240, 33);
  }
  void paint(Graphics &g) override {
    faceplate(g, {0, 0, 264, 286});
    faceplate(g, {272, 0, 384, 286});
    faceplate(g, {664, 0, 276, 286});
    auto text = [&](String t, int x, int y, int w, Colour c) {
      g.setColour(c);
      g.setFont(FontOptions(14, Font::bold));
      g.drawText(t, x, y, w, 24, Justification::centred);
    };
    text("MIXER CURVE", 0, 7, 264, gold);
    text("Unison", 280, 246, 115, violet);
    text("OSCILLATOR TUNING", 272, 7, 384, violet);
    text("INPUTS & GATES", 664, 7, 276, mint);
    const char *names[] = {"Variance", "Drift", "Tune span", "Noise HP",
                           "Instrument"};
    for (int i = 0; i < 5; i++)
      text(names[i], dials[i].getX(), i < 3 ? 52 : 36, 124, ink);
    text("Mixer gate hold", 664, 211, 276, mint);
    g.setColour(base);
    g.fillRoundedRectangle(18, 86, 228, 125, 6);
    g.setColour(ink.withAlpha(.16f));
    for (int i = -2; i <= 2; i++) {
      g.drawHorizontalLine(148 + i * 26, 23, 241);
      g.drawVerticalLine(132 + i * 49, 91, 206);
    }
    Path path;
    for (int i = -108; i <= 108; i++) {
      float v = i / 54.f;
      float y = model.getSelectedId() == 2 ? MixerModel::bus(v, shown)
                                           : std::tanh(.34f * v * shown);
      if (i == -108)
        path.startNewSubPath(132 + i, 148 - 56 * y);
      else
        path.lineTo(132 + i, 148 - 56 * y);
    }
    g.setColour(gold);
    g.strokePath(path, PathStrokeType(2.2f));
    text("Bus response at " + String(shown, 2) + "x", 0, 214, 264, ink);
  }
};
