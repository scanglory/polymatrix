#pragma once
// Included in the instrument namespace. Keep IDs and order stable for DAW
// automation.
constexpr Detail flowDials[] = {
    {"resB", "Resonance 2", 0, 1, .3f, 1},
    {"tracking", "Key tracking", 0, 1, 0, 1},
    {"fine", "Fine tune", -100, 100, 0, 1},
    {"glide", "Glide", 0, 10000, 0, .28f},
    {"spread", "Detune", 0, 30, 3, 1},
    {"master", "Volume", 0, 1, 1, 1},
    {"timeMs", "Delay time", 35, 780, 312, 1},
    {"offsetMs", "Delay spacing", -745, 745, -77, 1},
    {"flutter", "Delay motion", 0, 10, 2, 1}};
const Mode flowMenus[] = {
    {"routing",
     "Filter mode",
     {"Series HP / LP", "Parallel HP + LP", "Stereo LP / LP"},
     2},
    {"link", "Resonance link", {"Linked", "Independent"}, 0},
    {"vca", "VCA mode", {"Amp envelope", "Split", "Drone"}, 0},
    {"trigger", "Trigger", {"Single", "Multi"}, 0},
    {"division",
     "Clock",
     {"Free", "1/16", "1/8 triplet", "1/8", "Dotted 1/8", "1/4", "Dotted 1/4"},
     0},
    {"cross", "Feedback path", {"Follow Ember", "Stereo", "Ping pong"}, 0}};
constexpr float beats[]{0, .25f, 1.f / 3, .5f, .75f, 1, 1.5f};
// Keep existing automation and the first second of the time scale unchanged.
inline double envelopeMs(double ms, double limit, bool extended,
                         bool inverse = false) {
  if (!extended || ms <= 1000)
    return ms;
  double ratio = 9000. / (limit - 1000.);
  return 1000. + (ms - 1000.) * (inverse ? 1. / ratio : ratio);
}
inline double cutoffHz(double baseHz, bool wide) {
  if (!wide)
    return baseHz;
  if (baseHz < 100)
    return 20 + (baseHz - 40) * (80. / 60.);
  if (baseHz > 12000)
    return 12000 + (baseHz - 12000) * (8000. / 6000.);
  return baseHz;
}
const StringArray polyModes{
    "Stack all",      "Reset",           "Rotate",        "First free",
    "Reset + recall", "Rotate + recall", "First + recall"};
struct FlowPanel final : Component {
  ComboBox poly;
  std::array<Slider, 9> dials;
  std::array<ComboBox, 6> menus;
  ToggleButton legato{"Legato glide"}, longTimes{"10 s envelopes"},
      wide{"Wide filter"};
  std::vector<std::unique_ptr<State::SliderAttachment>> sliders;
  std::vector<std::unique_ptr<State::ComboBoxAttachment>> combos;
  std::unique_ptr<State::ButtonAttachment> legatoBind, longBind, wideBind;
  const Colour tint[3]{mint, gold, coral};
  int syncedMs = -1;
  int previousTime = -1, previousOffset = -999;
  FlowPanel(State &state) {
    for (int i = 0; i < 9; i++) {
      auto &k = dials[i];
      auto &spec = flowDials[i];
      addAndMakeVisible(k);
      k.setTitle(spec.label);
      k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
      k.setColour(Slider::rotarySliderFillColourId, tint[i / 3]);
      k.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
      k.setColour(Slider::textBoxBackgroundColourId, base);
      k.setTextBoxStyle(Slider::TextBoxBelow, false, 85, 21);
      sliders.push_back(
          std::make_unique<State::SliderAttachment>(state, spec.id, k));
      String unit = spec.hi == 1 ? "%" : (i == 2 || i == 4 ? " ct" : " ms");
      double scale = spec.hi == 1 ? 100 : 1;
      k.textFromValueFunction = [scale, unit, i](double v) {
        return String(v * scale, i == 8 || i == 4 ? 1 : 0) + unit;
      };
      k.valueFromTextFunction = [scale](const String &s) {
        return s.getDoubleValue() / scale;
      };
      k.updateText();
    }
    for (int i = 0; i < 6; i++) {
      auto &m = menus[i];
      auto &spec = flowMenus[i];
      addAndMakeVisible(m);
      m.setTitle(spec.name);
      m.addItemList(spec.items, 1);
      combos.push_back(
          std::make_unique<State::ComboBoxAttachment>(state, spec.id, m));
    }
    poly.addItemList(polyModes, 1);
    poly.setTitle("Voice allocation");
    addAndMakeVisible(poly);
    combos.push_back(
        std::make_unique<State::ComboBoxAttachment>(state, "allocation", poly));
    addAndMakeVisible(legato);
    legatoBind =
        std::make_unique<State::ButtonAttachment>(state, "legatoGlide", legato);
    addAndMakeVisible(wide);
    wideBind = std::make_unique<State::ButtonAttachment>(state, "wide", wide);
    addAndMakeVisible(longTimes);
    longBind =
        std::make_unique<State::ButtonAttachment>(state, "extended", longTimes);
    update(0);
  }
  void update(int ms, bool paired = false) {
    if (poly.isVisible() == paired) {
      poly.setVisible(!paired);
      repaint();
    }
    bool linked = menus[1].getSelectedId() == 1;
    bool sync = menus[4].getSelectedId() > 1;
    dials[0].setVisible(!linked);
    dials[6].setVisible(!sync);
    int time = int(dials[6].getValue()), offset = int(dials[7].getValue());
    if (time != previousTime || offset != previousOffset ||
        syncedMs != (sync ? ms : -1)) {
      previousTime = time;
      previousOffset = offset;
      syncedMs = sync ? ms : -1;
      repaint();
    }
  }
  void resized() override {
    for (int i = 0; i < 6; ++i)
      menus[i].setBounds(111 + 316 * (i / 2), 40 + (i % 2) * 39, 184, 32);
    for (int i = 0; i < 9; ++i)
      dials[i].setBounds(6 + 316 * (i / 3) + 99 * (i % 3), 149, 99, 96);
    wide.setBounds(15, 249, 133, 30);
    longTimes.setBounds(146, 249, 156, 30);
    legato.setBounds(326, 249, 134, 30);
    poly.setBounds(461, 249, 154, 30);
  }
  void paint(Graphics &g) override {
    auto label = [&](String name, Colour c, int x, int y, int w) {
      g.setColour(c);
      g.setFont(FontOptions(14, Font::bold));
      g.drawText(name, x, y, w, 22, Justification::centred);
    };
    const char *title[]{"DUAL FILTER", "PERFORMANCE", "STEREO DELAY"};
    const char *names[]{"Res 2",  "Tracking", "Fine tune", "Glide", "Detune",
                        "Volume", "Time",     "Spacing",   "Motion"};
    for (int i = 0; i < 3; i++) {
      int x = i * 316;
      faceplate(g, {float(x), 0, 308, 286});
      label(title[i], tint[i], x, 8, 308);
      g.setColour(base);
      g.drawHorizontalLine(119, x + 12, x + 296);
    }
    for (int i = 0; i < 6; i++)
      label(i == 1 ? String("Resonance") : flowMenus[i].name, ink,
            316 * (i / 2) + 3, 45 + (i % 2) * 39, 108);
    for (int i = 0; i < 9; i++)
      label(names[i], ink, 6 + 316 * (i / 3) + 99 * (i % 3), 124, 99);
    if (!dials[0].isVisible()) {
      label("LINKED", mint, 6, 172, 99);
      label("to Res 1", ink, 6, 198, 99);
    }
    auto baseTime = syncedMs > 0 ? float(syncedMs) : float(dials[6].getValue());
    if (!poly.isVisible())
      label("Unison in Mix", gold, 461, 253, 154);
    label("L  " +
              String(std::clamp(baseTime + float(dials[7].getValue()), 35.f,
                                780.f),
                     0) +
              " ms      R  " + String(baseTime, 0) + " ms",
          coral, 636, 253, 300);
    if (syncedMs >= 0) {
      label("HOST", coral, 638, 172, 99);
      label(syncedMs ? String(syncedMs) + " ms" : "No clock", ink, 638, 198,
            99);
    }
  }
};
