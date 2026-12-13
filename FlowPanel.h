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
const Mode delayOptions[]{
    {"echoCircuit", "Delay circuit", {"Classic", "Bright", "Dark"}, 0},
    {"echoClock",
     "Delay source",
     {"Host", "Arp / Tap", "Input L", "Input R"},
     0},
    {"echoLeft",
     "Left division",
     {"Spacing", "1/16", "1/8 triplet", "1/8", "Dotted 1/8", "1/4",
      "Dotted 1/4"},
     0},
    {"echoCV", "Delay time CV", {"CV ms", "CV ±33%", "CV steps"}, 0}};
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
const StringArray priorityModes{"Last note", "Low note", "High note"};
const StringArray glideModes{"Fixed time", "Fixed rate", "Exponential"};
const StringArray polyModes{
    "Stack all",      "Reset",           "Rotate",        "First free",
    "Reset + recall", "Rotate + recall", "First + recall"};
struct FlowPanel final : Component {
  ComboBox poly, priority, curve;
  ToggleButton boost{"Res boost"}, stages{"Stage sat"};
  std::unique_ptr<State::ButtonAttachment> boostLink, stagesLink;
  ToggleButton gated{"Gated glide"};
  std::atomic<float> *voiceMode;
  std::unique_ptr<State::ButtonAttachment> gatedLink;
  std::array<ComboBox, 4> echo;
  std::unique_ptr<SourceMenu> delaySource, circuitMenu;
  TextButton tapDelay{"Tap"};
  ToggleButton longDelay{"Long"};
  std::unique_ptr<State::ButtonAttachment> longLink;
  RangedAudioParameter *delayTempo = nullptr;
  double lastHit = -1, period = 0;
  int intervals = 0;
  void tapAt(double now) {
    const auto delta = now - lastHit;
    const bool restart = lastHit < 0 || delta > 2000 || delta < 200;
    lastHit = now;
    if (restart) {
      period = 0;
      intervals = 0;
    } else if (!intervals || std::abs(delta - period) > .2 * period) {
      period = delta;
      intervals = 1;
    } else {
      intervals = std::min(4, intervals + 1);
      period += (delta - period) / intervals;
      delayTempo->beginChangeGesture();
      delayTempo->setValueNotifyingHost(delayTempo->convertTo0to1(float(60000 / period)));
      delayTempo->endChangeGesture();
      echo[1].setSelectedId(5, sendNotificationSync);
      if (menus[4].getSelectedId() == 1)
        menus[4].setSelectedId(6, sendNotificationSync);
    }
    refreshTap(now);
  }
  void refreshTap(double now) {
    if (lastHit >= 0 && now - lastHit > 2000) {
      lastHit = -1;
      intervals = 0;
    }
    const bool active = echo[1].getSelectedId() == 5 && menus[4].getSelectedId() > 1;
    const String text = lastHit >= 0 && intervals < 2 ? "Tap " + String(intervals + 1) + "/3"
                        : active ? "Tap " + String(delayTempo->convertFrom0to1(delayTempo->getValue()), 1)
                                 : String("Tap");
    if (tapDelay.getButtonText() != text)
      tapDelay.setButtonText(text);
  }
  int freeRight = 0;
  int leftMs = 0;
  std::array<PanelDial, 9> dials;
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
    for (int i = 0; i < 4; i++) {
      auto &m = echo[i];
      auto &spec = delayOptions[i];
      addAndMakeVisible(m);
      m.setTitle(spec.name);
      m.addItemList(spec.items, 1);
      if (i == 0) {
        circuitMenu = std::make_unique<SourceMenu>(m, state, spec.id, "bucketLine",
                        StringArray{"Off", "BBD bright", "BBD dark"}, "Clocked delay");
        m.setTooltip("BBD modes compress and expand a clocked signal. Longer echoes lose more treble. Lower feedback before switching.");
      } else if (i == 1) {
        delaySource = std::make_unique<SourceMenu>(m, state, spec.id, "delayTapActive",
                                                 StringArray{"Off", "Delay tap"}, "Independent");
        delaySource->addClockRows(state, 4);
      } else
        combos.push_back(
            std::make_unique<State::ComboBoxAttachment>(state, spec.id, m));
    }
    delayTempo = state.getParameter("delayBpm");
    addAndMakeVisible(tapDelay);
    tapDelay.setTitle("Tap independent delay tempo");
    tapDelay.setTooltip("Tap three steady quarter notes. Select another clock source to leave delay tap.");
    tapDelay.onClick = [this] { tapAt(Time::getMillisecondCounterHiRes()); };
    addAndMakeVisible(longDelay);
    longDelay.setTitle("Long delay");
    longDelay.setTooltip("Extend free positive Time CV and host sync to 3 seconds. The readout shows the CV targets.");
    longLink = std::make_unique<State::ButtonAttachment>(state, "longDelay", longDelay);
    voiceMode = state.getRawParameterValue("voices");
    addAndMakeVisible(priority);
    priority.setTitle("Mono priority");
    priority.addItemList(priorityModes, 1);
    combos.push_back(std::make_unique<State::ComboBoxAttachment>(state, "monoPriority", priority));
    addAndMakeVisible(curve);
    curve.setTitle("Glide type");
    curve.addItemList(glideModes, 1);
    combos.push_back(std::make_unique<State::ComboBoxAttachment>(state, "glideType", curve));
    addAndMakeVisible(gated);
    gatedLink = std::make_unique<State::ButtonAttachment>(state, "gatedGlide", gated);
    poly.addItemList(polyModes, 1);
    poly.setTitle("Voice allocation");
    addAndMakeVisible(poly);
    combos.push_back(
        std::make_unique<State::ComboBoxAttachment>(state, "allocation", poly));
    addAndMakeVisible(legato);
    legatoBind =
        std::make_unique<State::ButtonAttachment>(state, "legatoGlide", legato);
    addAndMakeVisible(stages);
    stages.setTitle("Interstage saturation");
    stages.setTooltip("Soft saturation between filter stages. Most audible with high mixer levels. Off restores the original filter.");
    stagesLink = std::make_unique<State::ButtonAttachment>(state,"stageSaturation",stages);
    addAndMakeVisible(boost);
    boost.setTitle("Resonance boost");
    boost.setTooltip("Both filters can self-oscillate above 80% resonance, even with silent inputs. Start at low volume.");
    boostLink = std::make_unique<State::ButtonAttachment>(state, "resonanceBoost", boost);
    addAndMakeVisible(wide);
    wideBind = std::make_unique<State::ButtonAttachment>(state, "wide", wide);
    addAndMakeVisible(longTimes);
    longBind =
        std::make_unique<State::ButtonAttachment>(state, "extended", longTimes);
    update(0);
  }
  void update(int ms, bool paired = false, int left = 0) {
    refreshTap(Time::getMillisecondCounterHiRes());
    if (freeRight != ms) {
      freeRight = ms;
      repaint();
    }
    if (leftMs != left) {
      leftMs = left;
      repaint();
    }
    const bool mono = voiceMode->load() == 0.f;
    if (priority.isVisible() != mono || poly.isVisible() != (!mono && !paired)) {
      priority.setVisible(mono);
      poly.setVisible(!mono && !paired);
      repaint();
    }
    bool linked = menus[1].getSelectedId() == 1;
    bool sync = menus[4].getSelectedId() > 1;
    dials[0].setVisible(!linked);
    dials[6].setVisible(!sync || ms == 0);
    dials[7].setVisible(!sync || ms == 0 || echo[2].getSelectedId() <= 1);
    for (int i = 1; i < 4; i++)
      echo[i].setVisible(sync);
    menus[4].setBounds(644, 35, 140, 30);
    menus[5].setBounds(790, 35, 140, 30);
    echo[0].setBounds(790, 3, 140, 29);
    echo[1].setBounds(644, 90, 140, 29);
    echo[2].setBounds(790, 90, 140, 29);
    echo[3].setBounds(641, 209, 96, 31);
    echo[3].setVisible(sync && ms > 0);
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
    for (int i = 0; i < 2; ++i)
      menus[i].setBounds(111, 40 + i * 39, 184, 32);
    for (int i = 0; i < 9; ++i)
      dials[i].setBounds(6 + 316 * (i / 3) + 99 * (i % 3), 149, 99, 96);
    tapDelay.setBounds(639, 249, 95, 31);
    longDelay.setBounds(735, 249, 75, 31);
    stages.setBounds(77, 3, 112, 30);
    boost.setBounds(190, 3, 115, 30);
    wide.setBounds(15, 249, 133, 30);
    longTimes.setBounds(146, 249, 156, 30);
    legato.setBounds(326, 249, 134, 30);
    poly.setBounds(461, 249, 154, 30);
    priority.setBounds(poly.getBounds());
    menus[2].setBounds(326, 36, 151, 30);
    menus[3].setBounds(484, 36, 130, 30);
    curve.setBounds(326, 79, 151, 30);
    gated.setBounds(484, 79, 130, 30);
  }
  void paint(Graphics &g) override {
    auto label = [&](String name, Colour c, int x, int y, int w) {
      g.setColour(c);
      g.setFont(FontOptions(14, Font::bold));
      g.drawText(name, x, y, w, 22, Justification::centred);
    };
    const char *title[]{"FILTER", "PERFORMANCE", "STEREO DELAY"};
    const char *names[]{"Res 2",  "Tracking", "Fine tune", "Glide", "Detune",
                        "Volume", "Time",     "Spacing",   "Motion"};
    for (int i = 0; i < 3; i++) {
      int x = i * 316;
      faceplate(g, {float(x), 0, 308, 286});
      if (i == 1) {
        label("VCA MODE", gold, 326, 8, 151);
        label("TRIGGER", gold, 484, 8, 130);
      } else
        label(title[i], tint[i], x, 8, i == 0 ? 76 : 150);
      g.setColour(base);
      g.drawHorizontalLine(119, x + 12, x + 296);
    }
    label(syncedMs >= 0 ? "Clock source" : "Right clock", ink, 644, 66, 140);
    label(syncedMs >= 0 ? "Left division" : "Feedback path", ink, 790, 66, 140);
    for (int i = 0; i < 2; i++)
      label(i == 1 ? String("Resonance") : flowMenus[i].name, ink,
            316 * (i / 2) + 3, 45 + (i % 2) * 39, 108);
    for (int i = 0; i < 9; i++)
      label(i == 6 && syncedMs > 0            ? "Time CV"
            : i == 7 && !dials[7].isVisible() ? "Left time"
                                              : names[i],
            ink, 6 + 316 * (i / 3) + 99 * (i % 3), 124, 99);
    if (!dials[0].isVisible()) {
      label("LINKED", mint, 6, 172, 99);
      label("to Res 1", ink, 6, 198, 99);
    }
    auto baseTime = syncedMs > 0 ? float(syncedMs) : float(dials[6].getValue());
    if (!poly.isVisible() && !priority.isVisible())
      label("Unison in Mix", gold, 461, 253, 154);
    int l = syncedMs > 0 ? leftMs
                         : int(std::clamp(baseTime + float(dials[7].getValue()),
                                          35.f, 780.f));
    const bool showLong = syncedMs < 0 && longDelay.getToggleState() && freeRight > 0;
    label(syncedMs == 0 ? String("Waiting for clock") :
          "L " + String(showLong ? leftMs : l) + "  R " +
          String(showLong ? freeRight : roundToInt(baseTime)) + " ms", coral, 803, 253, 135);
    if (syncedMs > 0) {
      label("R " + String(syncedMs) + " ms", coral, 638, 166, 99);
      if (!dials[7].isVisible())
        label("L " + String(leftMs) + " ms", coral, 737, 166, 99);
    }
  }
};
