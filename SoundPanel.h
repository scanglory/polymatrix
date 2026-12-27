#pragma once
// Included in the instrument namespace after its parameter definitions.
struct SoundPanel final : Component {
  std::array<ComboBox, 8> choices;
  std::array<PanelDial, 18> knobs;
  std::array<TextButton, 4> syncButtons;
  std::array<std::unique_ptr<State::ButtonAttachment>, 4> syncBindings;
  std::vector<std::unique_ptr<State::ComboBoxAttachment>> menus;
  std::vector<std::unique_ptr<State::SliderAttachment>> dials;
  State &params;
  std::array<int, 4> lastSpan{-1, -1, -1, -1};
  int span(int i) const {
    if (!i)
      return 12;
    auto enabled = [&](String id) {
      return params.getRawParameterValue(id)->load() > .5f;
    };
    if (enabled("syncExpand") && enabled(syncIds[0]) && enabled(syncIds[i]))
      return 24;
    return int(params.getRawParameterValue("tuneSpan")->load());
  }
  void refreshTunes() {
    for (int i = 1; i < 4; i++) {
      int s = span(i);
      if (s != lastSpan[i]) {
        lastSpan[i] = s;
        knobs[i * 2].setEnabled(s != 0);
        knobs[i * 2].updateText();
      }
    }
  }
  SoundPanel(State &state, std::atomic<float> *extended) : params(state) {
    for (int i = 0; i < 4; i++) {
      auto &button = syncButtons[i];
      addAndMakeVisible(button);
      button.setTitle(syncLabels[i]);
      button.setButtonText(i ? String(i) + " > " +
                                   String(i + 1)
                             : String("Enable"));
      button.setClickingTogglesState(true);
      syncBindings[i] =
          std::make_unique<State::ButtonAttachment>(state, syncIds[i], button);
    }
    auto bind = [&](int index, String id, Colour tint, String unit) {
      auto &k = knobs[index];
      addAndMakeVisible(k);
      k.setTitle(state.getParameter(id)->getName(64));
      k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
      k.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
      k.setColour(Slider::textBoxBackgroundColourId,
                  index < 8 ? Colours::transparentBlack : Colour(0xff171b20));
      k.setTextBoxStyle(Slider::TextBoxBelow, false, 68, 18);
      k.setColour(Slider::rotarySliderFillColourId, tint);
      dials.push_back(std::make_unique<State::SliderAttachment>(state, id, k));
      auto scale = unit == "%" ? 100. : 1.;
      double limit = unit == " ms" ? details[index - 8].hi : 0;
      k.textFromValueFunction = [this, index, scale, unit, extended,
                                 limit](double x) {
        if (index < 8 && index % 2 == 0)
          x = MixerModel::tune(float(x), span(index / 2), false, false);
        if (limit)
          x = envelopeMs(x, limit, extended->load() > .5f);
        return String(x * scale, unit == " oct" ? 2 : 0) + unit;
      };
      k.valueFromTextFunction = [this, index, scale, extended,
                                 limit](const String &s) {
        if (index < 8 && index % 2 == 0)
          return s.getDoubleValue() * 12. / std::max(1, span(index / 2));
        if (limit)
          return envelopeMs(s.getDoubleValue(), limit, extended->load() > .5f,
                            true);
        return s.getDoubleValue() / scale;
      };
      k.updateText();
    };
    for (int i = 0; i < 4; ++i) {
      for (int j = 0; j < 2; ++j) {
        auto &c = choices[i * 2 + j];
        auto id = osc(i) + (j ? "Range" : "Shape");
        addAndMakeVisible(c);
        c.setTitle(state.getParameter(id)->getName(64));
        c.addItemList(j ? ranges : shapes, 1);
        menus.push_back(
            std::make_unique<State::ComboBoxAttachment>(state, id, c));
      }
      bind(2 * i, osc(i) + "Tune", violet, " ct");
      bind(2 * i + 1, osc(i) + "Level", gold, "%");
    }
    for (int i = 0; i < 10; ++i)
      bind(8 + i, details[i].id,
           i < 5    ? mint
           : i == 9 ? coral
                    : gold,
           i == 4               ? " oct"
           : details[i].hi == 1 ? "%"
                                : " ms");
  }
  void resized() override {
    for (int i = 0; i < 4; ++i) {
      int y = 30 + i * 63;
      syncButtons[i].setBounds(378, y + 12, 68, 34);
      choices[i * 2].setBounds(36, y + 12, 102, 34);
      choices[i * 2 + 1].setBounds(143, y + 12, 83, 34);
      for (int j = 0; j < 2; ++j)
        knobs[2 * i + j].setBounds(227 + 73 * j, y, 73, 60);
    }
    for (int i = 0; i < 10; ++i)
      knobs[8 + i].setBounds(464 + (i % 5) * 94, 46 + 139 * (i / 5), 94, 94);
  }
  void paint(Graphics &g) override {
    Panel::Print p{*this, g};
    p.plate({0, 0, 454, 286}, Panel::blue);
    p.plate({462, 0, 478, 286});
    p.knobs(*this);
    p.text("OSC", 2, 6, 33, 22);
    p.text("WAVEFORM", 36, 6, 102, 22);
    p.text("RANGE", 143, 6, 83, 22);
    p.text("TUNE", 227, 6, 73, 22);
    p.text("LEVEL", 300, 6, 73, 22);
    p.text("SYNC", 373, 6, 78, 22);
    for (int i = 0; i < 4; ++i) {
      p.title(String(i + 1), 2, 47 + i * 63, 33, 26);
      p.rule(9, 29.5f + i * 63, 445, 29.5f + i * 63);
    }
    p.title("FILTER ENVELOPE", 468, 4, 370, 24);
    p.title("AMPLIFIER ENVELOPE", 468, 144, 370, 24);
    p.rule(470, 141.5f, 931, 141.5f);
    p.rule(840, 10, 840, 276);
    const char *titles[] = {"Attack", "Decay", "Sustain", "Release", "Amount",
                            "Attack", "Decay", "Sustain", "Release", "Noise"};
    for (int i = 0; i < 10; ++i)
      p.text(titles[i], 464 + 94 * (i % 5), 26 + 139 * (i / 5), 94, 22);
  }
};
