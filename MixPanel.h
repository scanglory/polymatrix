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
StringArray tuningNames() {
  StringArray names{"0  Equal temperament"};
  for (int i = 1; i <= TuningBank::slots; ++i)
    names.add("Table " + String(i));
  return names;
}
struct MixPanel final : Component {
  ComboBox scale;
  TextButton importScale{"Load .syx"}, clearScale{"Reset"};
  std::unique_ptr<FileChooser> chooser;
  std::unique_ptr<State::ComboBoxAttachment> scaleLink;
  TuningBank &tunings;
  bool importFile(const File &file, int slot) {
    MemoryBlock bytes;
    return slot > 0 && file.getSize() <= 520 && file.loadFileAsData(bytes) &&
           tunings.parse(static_cast<const uint8_t *>(bytes.getData()),
                         int(bytes.getSize()), 0, slot);
  }
  std::function<void()> changed;
  ComboBox model, unison;
  ToggleButton noiseOut{"Apply HP to Noise Out and S/H"};
  ToggleButton offset{"Offset square & pulse"};
  ToggleButton expand{"Expand synced range to 24 st"};
  State::ComboBoxAttachment modelLink;
  std::unique_ptr<State::ComboBoxAttachment> unisonLink;
  State::ButtonAttachment expandLink, offsetLink, noiseLink;
  ToggleButton chord{"Release chord"};
  ToggleButton coupling{"DC mix"};
  ToggleButton hqDrive{"HQ drive"};
  ToggleButton organic{"Organic drift"};
  State::ButtonAttachment chordLink, couplingLink, driveLink, organicLink;
  Slider gateHold, taper, negative, positive, kneePoint;
  ComboBox curveControl;
  MixerModel::Curve displayedCurve() const {
    return {float(negative.getValue()),float(positive.getValue()),float(kneePoint.getValue())};
  }
  std::array<PanelDial, 5> dials;
  std::vector<std::unique_ptr<State::SliderAttachment>> links;
  std::atomic<float> *drive;
  float shown = 1;
  static ComboBox &fill(ComboBox &box) {
    box.addItemList({"Symmetric", "Asymmetric"}, 1);
    box.setTitle("Mixer curve");
    return box;
  }
  MixPanel(State &s, TuningBank &tables)
      : tunings(tables), modelLink(s, "mixerCurve", fill(model)),
        expandLink(s, "syncExpand", expand),
        offsetLink(s, "offsetPulses", offset),
        noiseLink(s, "filterNoiseOut", noiseOut),
        chordLink(s, "releaseChord", chord),
        couplingLink(s, "mixerDC", coupling),
        driveLink(s, "hqDrive", hqDrive),
        organicLink(s, "organicDrift", organic),
        drive(s.getRawParameterValue("drive")) {
    addAndMakeVisible(organic);
    organic.setTooltip("Set Drift above zero to hear shared pitch drift and subtle differences in ramp, triangle and pulse shape. Off uses repeating waves.");
    addAndMakeVisible(hqDrive);
    hqDrive.setTitle("HQ drive");
    hqDrive.setTooltip("Reduce aliasing in both mixer curves. Most audible on bright chords at high Drive.");
    addAndMakeVisible(coupling);
    coupling.setTitle("Mixer DC coupling");
    coupling.setTooltip("Pass steady CV into Mixer 1-4 and Noise from utility rows. The stereo output removes DC.");
    addAndMakeVisible(chord);
    chord.setTooltip("Keep the sounding chord through the shared release when all keys lift together.");
    addAndMakeVisible(scale);
    scale.setTitle("Tuning table");
    scale.addItemList(tuningNames(), 1);
    scaleLink =
        std::make_unique<State::ComboBoxAttachment>(s, "tuningTable", scale);
    addAndMakeVisible(importScale);
    addAndMakeVisible(clearScale);
    importScale.setTitle(
        "Load a MIDI tuning SysEx file into the selected user table");
    clearScale.setTitle("Reset this tuning table and live octave offsets");
    scale.onChange = [this] {
      importScale.setEnabled(scale.getSelectedId() > 1);
      importScale.setButtonText("Load .syx");
    };
    scale.onChange();
    importScale.onClick = [this] {
      const int slot = scale.getSelectedId() - 1;
      if (slot < 1)
        return;
      chooser = std::make_unique<FileChooser>(
          "Load tuning into table " + String(slot), File{}, "*.syx");
      chooser->launchAsync(
          FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
          [safe = Component::SafePointer<MixPanel>(this),
           slot](const FileChooser &fc) {
            if (!safe || fc.getResult() == File{} ||
                safe->scale.getSelectedId() != slot + 1)
              return;
            bool ok = safe->importFile(fc.getResult(), slot);
            safe->importScale.setButtonText(ok ? "Loaded" : "Invalid file");
            if (ok && safe->changed)
              safe->changed();
          });
    };
    clearScale.onClick = [this] {
      int slot = scale.getSelectedId() - 1;
      if (slot > 0) {
        auto &t = tunings.table[slot];
        t.publish({}, t.generation.load());
      }
      tunings.overlay.publish({}, tunings.overlay.generation.load());
      importScale.setButtonText("Load .syx");
      if (changed)
        changed();
    };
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
    addAndMakeVisible(curveControl);
    curveControl.setTitle("Mixer adjustment");
    curveControl.addItemList({"Taper", "Neg limit", "Pos limit", "Knee"}, 1);
    curveControl.setSelectedId(1, dontSendNotification);
    auto control = [&](Slider &slider, String id, String title, String tip, double reset) {
      addAndMakeVisible(slider);
      slider.setTitle(title);
      slider.setTooltip(tip + " Double-click to reset.");
      slider.setSliderStyle(Slider::LinearHorizontal);
      slider.setTextBoxStyle(Slider::TextBoxRight, false, 56, 24);
      slider.setColour(Slider::trackColourId, gold);
      slider.setColour(Slider::textBoxBackgroundColourId, base);
      slider.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
      links.push_back(std::make_unique<State::SliderAttachment>(s, id, slider));
      slider.setDoubleClickReturnValue(true, reset);
      slider.onValueChange = [this] { repaint(); };
    };
    control(taper, "mixerTaper", "Mixer taper", "Lower values push oscillator and noise inputs harder.", 3);
    control(negative, "mixNegative", "Negative limit", "Magnitude of the negative saturation limit.", MixerModel::original.negative);
    control(positive, "mixPositive", "Positive limit", "Positive saturation limit.", MixerModel::original.positive);
    control(kneePoint, "mixKnee", "Knee fraction", "Fraction of each limit where saturation starts.", MixerModel::original.knee);
    curveControl.onChange = model.onChange = [this] {
      bool active = model.getSelectedId() == 2;
      curveControl.setVisible(active);
      int id = 1;
      for (auto *slider : {&taper, &negative, &positive, &kneePoint}) {
        slider->setVisible(active && curveControl.getSelectedId() == id);
        ++id;
      }
      repaint();
    };
    model.onChange();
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
    scale.setBounds(284, 35, 182, 30);
    importScale.setBounds(472, 35, 102, 30);
    clearScale.setBounds(580, 35, 66, 30);
    curveControl.setBounds(12, 214, 99, 27);
    for (auto *slider : {&taper, &negative, &positive, &kneePoint})
      slider->setBounds(112, 212, 141, 30);
    offset.setBounds(8, 244, 155, 32);
    hqDrive.setBounds(164,244,96,32);
    model.setBounds(12, 40, 137, 34);
    coupling.setBounds(156, 40, 104, 34);
    noiseOut.setBounds(675, 180, 256, 28);
    chord.setBounds(675, 211, 254, 28);
    gateHold.setBounds(750, 241, 174, 31);
    for (int i = 0; i < 5; i++)
      dials[i].setBounds((i < 3 ? 279 + 125 * i : 670 + 130 * (i - 3)), i < 3 ? 93 : 62, 124,
                         i < 3 ? 110 : 114);
    organic.setBounds(282,204,132,34);
    expand.setBounds(417,204,234,34);
    unison.setBounds(396, 242, 240, 33);
  }
  void paint(Graphics &g) override {
    Panel::Print p{*this, g};
    p.plate({0, 0, 264, 286});
    p.plate({272, 0, 384, 286}, Panel::blue);
    p.plate({664, 0, 276, 286});
    p.knobs(*this);
    String heading = "MIXER CURVE";
    if (model.getSelectedId() == 2) {
      const float knee = MixerModel::onset(shown, float(taper.getValue()), displayedCurve());
      heading = "KNEE  " + (knee > 1.f ? String(">100%") : String(roundToInt(100 * knee)) + "%")
                + "   /   " + String(shown, 2) + "x";
    }
    p.title(heading, 0, 8, 264, 26);
    p.text("UNISON", 280, 247, 115, 24);
    p.title("OSCILLATOR TUNING", 272, 6, 384, 26);
    p.title("INPUTS & GATES", 664, 8, 276, 26);
    const char *names[] = {"Variance", "Drift", "Tune span", "Noise HP",
                           "Instrument"};
    for (int i = 0; i < 5; i++)
      p.text(names[i], dials[i].getX(), i < 3 ? 70 : 37, 124, 24);
    p.text("GATE HOLD", 672, 245, 78, 24);
    p.window({18, 84, 228, 127});
    g.setColour(Panel::white.withAlpha(.13f));
    for (int i = -2; i <= 2; i++) {
      g.drawHorizontalLine(148 + i * 26, 23, 241);
      g.drawVerticalLine(132 + i * 49, 89, 206);
    }
    const auto limits = displayedCurve();
    const float yScale = model.getSelectedId() == 2 ? 56.f / std::max({1.f, limits.negative, limits.positive}) : 56.f;
    Path path;
    for (int i = -108; i <= 108; i++) {
      float v = i / 54.f;
      float y = model.getSelectedId() == 2 ? MixerModel::bus(v, shown, limits)
                                           : std::tanh(.34f * v * shown);
      if (i == -108)
        path.startNewSubPath(132 + i, 148 - yScale * y);
      else
        path.lineTo(132 + i, 148 - yScale * y);
    }
    g.setColour(gold.withAlpha(.16f));
    g.strokePath(path, PathStrokeType(8.f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour(gold);
    g.strokePath(path, PathStrokeType(2.4f, PathStrokeType::curved, PathStrokeType::rounded));
    if (model.getSelectedId() != 2)
      p.note("Bus response at " + String(shown, 2) + "x", 0, 215, 264, 24, 15);
  }
};
