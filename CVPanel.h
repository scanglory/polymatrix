#pragma once
const StringArray cvSources{
    "DC",         "Main LFO",   "Aux LFO",    "Filter env", "Amp env",
    "Filter end", "Amp end",    "Key gate",   "Wheel",      "Velocity",
    "Pressure",   "External L", "External R", "Osc 1",      "Osc 2",
    "Osc 3",      "Osc 4",      "Noise",      "Key pitch"};
const StringArray cvTargets{
    "Unpatched", "Cutoff 1", "Cutoff 2", "Env amount", "VCA 1",     "VCA 2",
    "Time 1",    "Time 2",   "Feedback", "Feedback 2", "Delay mix", "Pitch 1",
    "Pitch 2",   "Pitch 3",  "Pitch 4",  "Main rate",  "Aux rate"};
const StringArray triggers{"Keyboard",     "Silent",      "Filter end",
                           "Amp end",      "Main LFO",    "Aux LFO",
                           "External L",   "External R",  "Attenuator 1",
                           "Attenuator 2", "Attenuator 3"};
String cvId(int i) { return "utility" + String(i); }
String cvName(int i) {
  if (i < 2)
    return i == 0 ? "Filter trigger" : "Amp trigger";
  const char *labels[] = {" input", " control", " destination", " amount"};
  return "Attenuator " + String(1 + (i - 2) / 4) + labels[(i - 2) % 4];
}
StringArray cvOptions(int i) {
  if (i < 2)
    return triggers;
  if ((i - 2) % 4 == 2)
    return cvTargets;
  auto opts = cvSources;
  if ((i - 2) % 4 == 1)
    opts.set(0, "Off");
  return opts;
}
struct CVPanel final : Component {
  std::array<ComboBox, 14> menus;
  std::array<Slider, 3> amount;
  std::vector<std::unique_ptr<State::SliderAttachment>> sliders;
  std::vector<std::unique_ptr<State::ComboBoxAttachment>> combos;
  CVPanel(State &s) {
    for (int i = 0; i < 14; i++) {
      if (i >= 2 && (i - 2) % 4 == 3) {
        auto &k = amount[(i - 2) / 4];
        addAndMakeVisible(k);
        k.setTitle(cvName(i));
        k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle(Slider::TextBoxRight, false, 66, 23);
        k.setColour(Slider::rotarySliderFillColourId, gold);
        k.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        k.setColour(Slider::textBoxBackgroundColourId, base);
        sliders.push_back(
            std::make_unique<State::SliderAttachment>(s, cvId(i), k));
        k.textFromValueFunction = [](double x) {
          return String(std::abs(x) < .0005 ? 0. : x * 100, 1) + "%";
        };
        k.valueFromTextFunction = [](String x) {
          return x.getDoubleValue() / 100;
        };
        k.setDoubleClickReturnValue(true, 0);
        k.updateText();
      } else {
        auto &m = menus[i];
        m.setTitle(cvName(i));
        m.addItemList(cvOptions(i), 1);
        addAndMakeVisible(m);
        combos.push_back(
            std::make_unique<State::ComboBoxAttachment>(s, cvId(i), m));
        m.onChange = [this] { repaint(); };
      }
    }
  }
  void resized() override {
    menus[0].setBounds(19, 80, 179, 34);
    menus[1].setBounds(19, 171, 179, 34);
    for (int i = 0; i < 3; i++) {
      int j = 2 + i * 4, y = 54 + i * 64;
      menus[j].setBounds(270, y, 149, 33);
      menus[j + 1].setBounds(431, y, 149, 33);
      amount[i].setBounds(590, y - 14, 147, 60);
      menus[j + 2].setBounds(753, y, 166, 33);
    }
  }
  void paint(Graphics &g) override {
    faceplate(g, {0, 0, 217, 286});
    faceplate(g, {225, 0, 715, 286});
    auto label = [&](String t, int x, int y, int w, Colour c) {
      g.setColour(c);
      g.setFont(FontOptions(14, Font::bold));
      g.drawText(t, x, y, w, 24, Justification::centred);
    };
    label("ENVELOPE GATES", 0, 10, 217, mint);
    label("Filter trigger", 0, 49, 217, ink);
    label("Amp trigger", 0, 140, 217, ink);
    label(menus[0].getSelectedId() == 3 ? "Filter loop" : "", 0, 114, 217,
          mint);
    label(menus[1].getSelectedId() == 4 ? "Amp loop" : "", 0, 205, 217, mint);
    label("Self-patch end to loop", 0, 248, 217, mint);
    label("INPUT", 270, 10, 149, gold);
    label("GAIN CV", 431, 10, 149, gold);
    label("AMOUNT", 590, 10, 147, gold);
    label("OUTPUT", 753, 10, 166, gold);
    for (int i = 0; i < 3; i++)
      label(String(i + 1), 229, 59 + 64 * i, 39, gold);
    bool sum = menus[4].getSelectedId() == 1 && menus[0].getSelectedId() != 9 &&
               menus[1].getSelectedId() != 9;
    label(sum ? "Attenuator 1 feeds 2" : "Attenuator 1 independent", 234, 248,
          252, mint);
    label("DC supplies a constant level", 501, 248, 245, ink);
    label("Double-click to reset", 749, 248, 180, ink);
  }
};
