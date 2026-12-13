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
String waveRowId(int jack) {
  return osc(jack / 2) + (jack % 2 ? "PWMRow" : "FMRow");
}
struct AudioPanel final : Component {
  ToggleButton freeWaves{"Free-running wave outputs"};
  State::ButtonAttachment freeLink;
  std::array<ComboBox, 12> choices;
  std::array<ComboBox, 4> pwm;
  std::array<TextButton,8> multLink;
  void showMults(const CVPanel &cv) {
    // SourceMenu exposes the resolved socket choice, including host automation.
    std::array<unsigned,8> groups{};
    for(int g=0;g<2;++g) {
      bool driven=false;
      for(int j=4*g;j<4*g+4;++j) {
        int id=cv.socket[j].getSelectedId()-1;
        driven |= id>0 && id<=ControlVoltage::rows;
      }
      if(!driven) continue;
      for(int j=4*g;j<4*g+4;++j) {
        int jack=cv.socket[j].getSelectedId()-ControlVoltage::waveBase-2;
        if(jack>=0 && jack<8) groups[jack]|=1u<<g;
      }
    }
    for(int j=0;j<8;++j) {
      auto &link=multLink[j];
      auto &menu=j%2 ? pwm[j/2] : choices[3*(j/2)+1];
      menu.setVisible(!groups[j]);
      link.setVisible(groups[j]!=0);
      if(groups[j]) link.setButtonText(groups[j]==3 ? "Mult 1 + 2" : groups[j]==1 ? "Mult 1" : "Mult 2");
    }
  }
  std::array<PanelDial, 16> knobs;
  std::vector<std::unique_ptr<SourceMenu>> patches;
  std::vector<std::unique_ptr<State::ComboBoxAttachment>> combos;
  std::vector<std::unique_ptr<State::SliderAttachment>> bindings;
  AudioPanel(State &s) : freeLink(s, "freeWaves", freeWaves) {
    for(int j=0;j<8;++j) {
      addChildComponent(multLink[j]);
      multLink[j].setTitle("Edit mult routing for "+multWaveChoices[j+1]);
      multLink[j].setTooltip("Open CV mults. Disconnect this jack to restore the previous source.");
    }
    addAndMakeVisible(freeWaves);
    freeWaves.setTooltip("Bypass the amp envelope on the two optional "
                         "oscillator buses. These can sound continuously.");

    for (int i = 0; i < 4; i++) {
      addAndMakeVisible(pwm[i]);
      pwm[i].setTitle("Osc " + String(i + 1) + " PWM source");
      pwm[i].addItemList(pwmChoices, 1);
      patches.push_back(std::make_unique<SourceMenu>(
          pwm[i], s, osc(i) + "PWMSource", waveRowId(2 * i + 1), waveRows,
          "Utilities"));
      for (int j = 0; j < 3; j++) {
        auto &box = choices[3 * i + j];
        auto id = osc(i) + audioSuffix[j];
        addAndMakeVisible(box);
        box.setTitle(s.getParameter(id)->getName(64));
        box.addItemList(j == 0   ? mixChoices
                        : j == 1 ? fmChoices
                                 : gainChoices,
                        1);
        if (j == 1)
          patches.push_back(std::make_unique<SourceMenu>(
              box, s, id, waveRowId(2 * i), waveRows, "Utilities"));
        else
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
    freeWaves.setBounds(16, 254, 256, 29);
    for (int i = 0; i < 4; i++) {
      int y = 25 + 57 * i;
      choices[i * 3].setBounds(461, y + 11, 118, 35);
      choices[i * 3 + 1].setBounds(44, y + 11, 120, 35);
      choices[i * 3 + 2].setBounds(586, y + 11, 120, 35);
      pwm[i].setBounds(247, y + 11, 124, 35);
      multLink[i*2].setBounds(choices[3*i+1].getBounds());
      multLink[i*2+1].setBounds(pwm[i].getBounds());
      for (int j = 0; j < 4; j++)
        knobs[4 * i + j].setBounds(j < 2 ? 165 + 207 * j : 712 + 110 * (j - 2),
                                   y, j < 2 ? 78 : 108, 56);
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
    label("Osc 1 + 2 / 3 + 4", 262, 259, 174, ink);
    label("Utility sources follow the Amount and Gain CV on the CV page", 462,
          259, 474, ink);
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
      label(String(i + 1), 2, 42 + 57 * i, 40, ink);
      g.setColour(base);
      g.drawHorizontalLine(24 + 57 * i, 9, 448);
      g.drawHorizontalLine(24 + 57 * i, 465, 928);
    }
  }
};
