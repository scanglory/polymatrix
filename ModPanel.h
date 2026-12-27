#pragma once
constexpr Detail modDials[] = {{"mainHz", "Main rate", .07f, 1300, 5, .17f},
                               {"pitchAmt", "Pitch amount", 0, 200, 35, 1},
                               {"cutAmt", "Cutoff amount", -4, 4, 0, 1},
                               {"widthAmt", "PWM amount", 0, .09f, 0, 1},
                               {"wheelMin", "Wheel floor", 0, 1, 0, 1},
                               {"auxRate", "Aux rate", .07f, 520, .5f, .2f},
                               {"auxAmt", "Aux cutoff", -4, 4, 0, 1},
                               {"velAmt", "Velocity depth", -1, 1, 0, 1},
                               {"pressAmt", "Pressure depth", -1, 1, 0, 1}};
const StringArray destinations{
    "Pitch 1", "Pitch 2", "Pitch 3", "Pitch 4", "Pulse width", "Drive",
    "Cutoff",  "Spacing", "Res 1",   "Res 2",   "Delay mix",   "Feedback"};
const Mode modMenus[] = {
    {"shapeMain",
     "Main shape",
     {"Sine", "Saw", "Ramp", "Square", "Staircase", "Smooth random",
      "Sample & hold"},
     0},
    {"pitchGroup", "Pitch group", {"All oscillators", "1 and 3", "2 and 4"}, 0},
    {"shapeAux", "Aux shape", {"Triangle", "Square"}, 0},
    {"velTarget", "Velocity target", destinations, 6},
    {"pressTarget", "Pressure target", destinations, 6}};
StringArray bendChoices() {
  StringArray items;
  for (int i = 0; i <= 12; ++i)
    items.add(i == 0 ? String("Off") : String(i) + " st");
  return items;
}
const StringArray velocityCurves{"Linear", "Base", "Hard", "Soft"};
struct ModPanel final : Component {
  ComboBox bend, response;
  ToggleButton polarity{"Unipolar square"}, extended{"CV up to 620 Hz"};
  State::ButtonAttachment polarityLink, extendedLink;
  std::array<PanelDial, 9> dials;
  std::array<ComboBox, 5> menus;
  std::vector<std::unique_ptr<State::SliderAttachment>> sliders;
  std::vector<std::unique_ptr<State::ComboBoxAttachment>> combos;
  ModPanel(State &s) : polarityLink(s, "positiveSquare", polarity),
                       extendedLink(s, "extendAux", extended) {
    addAndMakeVisible(response);
    response.setTitle("Keyboard velocity curve");
    response.addItemList(velocityCurves, 1);
    combos.push_back(std::make_unique<State::ComboBoxAttachment>(
        s, "velocityCurve", response));
    addAndMakeVisible(polarity);
    addAndMakeVisible(extended);
    addAndMakeVisible(bend);
    bend.setTitle("Pitch bend range in semitones");
    bend.addItemList(bendChoices(), 1);
    combos.push_back(std::make_unique<State::ComboBoxAttachment>(s, "bendRange", bend));
    for (int i = 0; i < 9; i++) {
      auto &k = dials[i];
      auto &d = modDials[i];
      addAndMakeVisible(k);
      k.setTitle(d.label);
      k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
      k.setColour(Slider::rotarySliderFillColourId, i < 5   ? violet
                                                    : i < 7 ? mint
                                                            : gold);
      k.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
      k.setColour(Slider::textBoxBackgroundColourId, base);
      k.setTextBoxStyle(Slider::TextBoxBelow, false, 85, 21);
      sliders.push_back(std::make_unique<State::SliderAttachment>(s, d.id, k));
      String unit = i == 0 || i == 5   ? " Hz"
                    : i == 1           ? " ct"
                    : i == 2 || i == 6 ? " oct"
                                       : "%";
      double scale = unit == "%" ? 100 : 1;
      k.textFromValueFunction = [unit, scale](double v) {
        return String(scale * v, unit == " Hz" || unit == " oct" ? 2 : 1) +
               unit;
      };
      k.valueFromTextFunction = [scale](const String &t) {
        return t.getDoubleValue() / scale;
      };
      k.updateText();
    }
    for (int i = 0; i < 5; i++) {
      auto &m = menus[i];
      auto &spec = modMenus[i];
      addAndMakeVisible(m);
      m.setTitle(spec.name);
      m.addItemList(spec.items, 1);
      combos.push_back(
          std::make_unique<State::ComboBoxAttachment>(s, spec.id, m));
    }
  }
  void resized() override {
    response.setBounds(811, 246, 114, 30);
    polarity.setBounds(16, 245, 204, 32);
    bend.setBounds(340, 244, 110, 32);
    extended.setBounds(492, 245, 185, 32);
    menus[0].setBounds(15, 56, 212, 32);
    menus[1].setBounds(242, 56, 208, 32);
    menus[2].setBounds(492, 56, 174, 32);
    for (int i = 0; i < 5; i++)
      dials[i].setBounds(6 + 91 * i, 132, 91, 103);
    for (int i = 0; i < 2; i++) {
      dials[i + 5].setBounds(482 + i * 97, 132, 97, 103);
      dials[i + 7].setBounds(836, 34 + i * 105, 100, 99);
      menus[i + 3].setBounds(708, 85 + i * 105, 125, 32);
    }
  }
  void paint(Graphics &g) override {
    Panel::Print p{*this, g};
    p.plate({0, 0, 466, 286});
    p.plate({474, 0, 210, 286});
    p.plate({692, 0, 248, 286}, Panel::yellow);
    p.knobs(*this);
    p.title("MAIN MODULATION", 0, 6, 466, 26);
    p.title("AUX LFO", 474, 6, 210, 26);
    p.title("EXPRESSION", 692, 6, 248, 26);
    p.text("Waveform", 15, 33, 212, 22);
    p.text("Pitch group", 242, 33, 208, 22);
    p.text("Waveform", 490, 33, 178, 22);
    // Boxed in the colour of the section each amount reaches.
    const char *names[] = {"Rate",      "Pitch", "Cutoff", "Width",
                           "Wheel min", "Rate",  "Cutoff"};
    const Colour reach[]{{}, Panel::blue, Panel::green, Panel::blue, {}, {}, Panel::green};
    for (int i = 0; i < 7; i++)
      if (reach[i].isTransparent())
        p.text(names[i], dials[i].getX(), 107, dials[i].getWidth(), 23);
      else
        p.boxed(names[i], dials[i].getX(), 107, dials[i].getWidth(), 23, reach[i]);
    p.text("Velocity", 708, 59, 125, 23);
    p.text("Pressure", 708, 164, 125, 23);
    p.text("Key curve", 702, 250, 105, 23);
    p.text("Pitch bend", 226, 249, 112, 23);
    p.rule(705, 137.5f, 927, 137.5f);
  }
};
