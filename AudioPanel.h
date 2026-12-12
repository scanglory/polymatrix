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
const StringArray pwmChoices{"Follow FM", "Off",    "Osc 1",      "Osc 2",
                             "Osc 3",     "Osc 4",  "External L", "External R",
                             "Main LFO",  "Aux LFO"};
struct AudioPanel final : Component {
  std::array<ComboBox, 12> choices;
  std::array<ComboBox, 4> pwm;
  std::array<Slider, 16> knobs;
  std::vector<std::unique_ptr<State::ComboBoxAttachment>> combos;
  std::vector<std::unique_ptr<State::SliderAttachment>> bindings;
  AudioPanel(State &s) {
    for (int i = 0; i < 4; i++) {
      addAndMakeVisible(pwm[i]);
      pwm[i].setTitle("Osc " + String(i + 1) + " PWM source");
      pwm[i].addItemList(pwmChoices, 1);
      combos.push_back(std::make_unique<State::ComboBoxAttachment>(
          s, osc(i) + "PWMSource", pwm[i]));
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
      choices[i * 3].setBounds(461, y + 11, 118, 35);
      choices[i * 3 + 1].setBounds(44, y + 11, 120, 35);
      choices[i * 3 + 2].setBounds(586, y + 11, 120, 35);
      pwm[i].setBounds(247, y + 11, 124, 35);
      for (int j = 0; j < 4; j++)
        knobs[4 * i + j].setBounds(j < 2 ? 165 + 207 * j : 712 + 110 * (j - 2),
                                   y, j < 2 ? 78 : 108, 60);
    }
  }
  void paint(Graphics &g) override {
    faceplate(g, {0, 0, 454, 286});
    faceplate(g, {458, 0, 482, 286});
    auto label = [&](String name, int x, int y, int w, Colour c) {
      g.setFont(FontOptions(14, Font::bold));
      g.setColour(c);
      g.drawText(name, x, y, w, 20, Justification::centred);
    };
    label("Osc", 2, 5, 40, ink);
    label("FM source", 44, 5, 120, violet);
    label("Linear FM", 165, 5, 78, violet);
    label("PWM source", 247, 5, 124, violet);
    label("Width", 372, 5, 78, violet);
    label("Mixer input", 461, 5, 118, gold);
    label("Gain source", 586, 5, 120, gold);
    label("Depth", 712, 5, 108, gold);
    label("Level", 822, 5, 108, gold);
    for (int i = 0; i < 4; i++) {
      label(String(i + 1), 2, 47 + 63 * i, 40, ink);
      g.setColour(base);
      g.drawHorizontalLine(28 + 63 * i, 9, 448);
      g.drawHorizontalLine(28 + 63 * i, 465, 928);
    }
  }
};
