#pragma once
const StringArray mixChoices{"Normal", "Osc 1",      "Osc 2",      "Osc 3",
                             "Osc 4",  "External L", "External R", "Silent"};
const StringArray fmChoices{"Off",        "Osc 1",    "Osc 2",
                            "Osc 3",      "Osc 4",    "External L",
                            "External R", "Main LFO", "Aux LFO"};
const StringArray gainChoices{"Off",        "Wheel",   "Velocity", "Pressure",
                              "Filter env", "Amp env", "Main LFO", "Aux LFO"};
const char *const audioSuffix[]{"Input", "Source", "GainCV",
                                "FM",    "PWM",    "CVDepth"};
const char *const audioLabels[]{" input",     " mod source",  " gain source",
                                " linear FM", " pulse depth", " gain depth"};
struct AudioPanel final : Component {
  std::array<ComboBox, 12> choices;
  std::array<Slider, 16> knobs;
  std::vector<std::unique_ptr<State::ComboBoxAttachment>> combos;
  std::vector<std::unique_ptr<State::SliderAttachment>> bindings;
  AudioPanel(State &s) {
    for (int i = 0; i < 4; i++) {
      for (int j = 0; j < 3; j++) {
        auto &box = choices[3 * i + j];
        auto id = osc(i) + audioSuffix[j];
        addAndMakeVisible(box);
        box.setTitle(s.getParameter(id)->getName(64));
        box.addItemList(j == 0   ? mixChoices
                        : j == 1 ? fmChoices
                                 : gainChoices,
                        1);
        combos.push_back(
            std::make_unique<State::ComboBoxAttachment>(s, id, box));
      }
      for (int j = 0; j < 4; j++) {
        auto &k = knobs[4 * i + j];
        auto id = osc(i) + (j == 3 ? "Level" : audioSuffix[3 + j]);
        addAndMakeVisible(k);
        k.setTitle(s.getParameter(id)->getName(64));
        k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle(Slider::TextBoxBelow, false, 76, 18);
        k.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        k.setColour(Slider::textBoxBackgroundColourId, base);
        k.setColour(Slider::rotarySliderFillColourId, j < 2 ? violet : gold);
        bindings.push_back(std::make_unique<State::SliderAttachment>(s, id, k));
        k.textFromValueFunction = [j](double v) {
          if (std::abs(v) < (j == 0 ? .5 : .0005))
            v = 0;
          return j == 0 ? String(v, 0) + " Hz"
                        : String(v * 100, j == 1 ? 1 : 0) + "%";
        };
        k.valueFromTextFunction = [j](const String &t) {
          return t.getDoubleValue() / (j == 0 ? 1. : 100.);
        };
        k.updateText();
      }
    }
  }
  void resized() override {
    for (int i = 0; i < 4; i++) {
      int y = 30 + 63 * i;
      choices[i * 3].setBounds(415, y + 11, 153, 35);
      choices[i * 3 + 1].setBounds(55, y + 11, 142, 35);
      choices[i * 3 + 2].setBounds(575, y + 11, 148, 35);
      for (int j = 0; j < 4; j++)
        knobs[4 * i + j].setBounds(j < 2 ? 203 + 101 * j : 728 + 100 * (j - 2),
                                   y, 98, 60);
    }
  }
  void paint(Graphics &g) override {
    faceplate(g, {0, 0, 404, 286});
    faceplate(g, {411, 0, 529, 286});
    auto label = [&](String name, int x, int y, int w, Colour c) {
      g.setFont(FontOptions(14, Font::bold));
      g.setColour(c);
      g.drawText(name, x, y, w, 20, Justification::centred);
    };
    label("Osc", 6, 5, 45, ink);
    label("Mod source", 55, 5, 142, violet);
    label("Linear FM", 203, 5, 98, violet);
    label("Width", 304, 5, 98, violet);
    label("Mixer input", 415, 5, 153, gold);
    label("Gain source", 575, 5, 148, gold);
    label("Depth", 728, 5, 98, gold);
    label("Level", 828, 5, 98, gold);
    for (int i = 0; i < 4; i++) {
      label(String(i + 1), 6, 47 + 63 * i, 45, ink);
      g.setColour(base);
      g.drawHorizontalLine(28 + 63 * i, 9, 397);
      g.drawHorizontalLine(28 + 63 * i, 420, 928);
    }
  }
};
