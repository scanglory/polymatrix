#pragma once
// UI snapshots store normalized parameter values only. The user's recorded
// sequences are shared between slots and never replaced by factory recipes.
struct SoundStrip final : Component {
  using Values = std::vector<float>;
  Instrument &synth;
  PatchPanel &bay;
  std::vector<RangedAudioParameter *> params;
  std::array<Values, std::size(Factory::bank)> bank;
  ComboBox selector;
  Slider tone;
  std::unique_ptr<State::SliderAttachment> toneLink;
  TextButton prev{"<"}, next{">"}, a{"A"}, b{"B"}, copy{"Copy A to B"};
  int selected = -1, origin = -1;
  unsigned generation = 0;
  bool sideB = false;
  Values other;
  int otherOrigin = -1;
  std::function<void()> switched; // Undo steps belong to one side of A/B.
  Values snapshot() const {
    Values v;
    v.reserve(params.size());
    for (auto *p : params)
      v.push_back(p->getValue());
    return v;
  }
  int identify() const {
    for (size_t i = 0; i < bank.size(); i++) {
      bool same = true;
      for (size_t j = 0; j < params.size(); j++)
        if (std::abs(params[j]->getValue() - bank[i][j]) > 1.e-6f) {
          same = false;
          break;
        }
      if (same)
        return int(i);
    }
    return -1;
  }
  explicit SoundStrip(Instrument &s, PatchPanel &panel) : synth(s), bay(panel) {
    for (auto *p : s.getParameters())
      if (auto *v = dynamic_cast<RangedAudioParameter *>(p);
          v && v->paramID != "toneAB" && v->paramID != "deepTone" &&
          v->paramID != "morphMixer")
        params.push_back(v);
    String group;
    for (size_t i = 0; i < bank.size(); i++) {
      const auto &entry = Factory::bank[i];
      if (group != entry.family) {
        group = entry.family;
        selector.addSectionHeading(group);
      }
      selector.addItem(entry.name, int(i + 1));
      for (auto *p : params)
        bank[i].push_back(p->getDefaultValue());
      Factory::recipe(
          entry,
          [&](String id, float value) {
            auto *p = s.state.getParameter(id);
            auto it = std::find(params.begin(), params.end(), p);
            jassert(it != params.end());
            if (it != params.end())
              bank[i][it - params.begin()] = p->convertTo0to1(value);
          },
          [](double, int, double) {});
    }
    addAndMakeVisible(tone);
    tone.setTitle("Tone A to B");
    tone.setSliderStyle(Slider::LinearHorizontal);
    tone.setTextBoxStyle(Slider::NoTextBox, true, 0, 0);
    tone.setTextValueSuffix("%");
    tone.setColour(Slider::trackColourId, mint);
    tone.setColour(Slider::thumbColourId, gold);
    toneLink =
        std::make_unique<State::SliderAttachment>(s.state, "toneAB", tone);
    tone.textFromValueFunction = [](double x) { return String(roundToInt(x)); };
    tone.updateText();
    addAndMakeVisible(selector);
    selector.setTitle("Factory sound");
    for (auto *button : {&prev, &next, &a, &b, &copy})
      addAndMakeVisible(button);
    prev.setTitle("Previous sound");
    next.setTitle("Next sound");
    a.setTitle("Compare sound A");
    b.setTitle("Compare sound B");
    prev.setTooltip("Load the previous factory sound.");
    next.setTooltip("Load the next factory sound.");
    selector.setTooltip("Choose a factory sound.");
    tone.setTooltip("Slides between sound A and sound B. Copy one to the other, change a few knobs, then blend.");
    a.setTooltip("Switch to sound A. A and B are two versions of the sound you can flip between.");
    b.setTooltip("Switch to sound B. A and B are two versions of the sound you can flip between.");
    copy.setTooltip("Replace the other sound with the current settings.");
    selector.onChange = [this] { load(selector.getSelectedId() - 1); };
    prev.onClick = [this] {
      load(origin < 0 ? int(bank.size()) - 1
                      : (origin + int(bank.size()) - 1) % int(bank.size()));
    };
    next.onClick = [this] { load((origin + 1) % int(bank.size())); };
    a.onClick = [this] {
      if (sideB)
        swap();
      else
        endpoint();
    };
    b.onClick = [this] {
      if (!sideB)
        swap();
      else
        endpoint();
    };
    copy.onClick = [this] {
      other = snapshot();
      otherOrigin = origin;
      publish();
      refresh();
    };
    resetComparison();
  }
  void resetComparison() {
    generation = synth.stateGeneration.load();
    if (switched) switched();
    auto scene = synth.pair.snapshot();
    sideB = bool(scene.getProperty("editingB", false));
    origin = identify();
    other = snapshot();
    otherOrigin = origin;
    if (scene.isValid()) {
      otherOrigin = -1;
      for (size_t i = 0; i < params.size(); ++i)
        other[i] = TonePair::value(scene, *params[i]);
      for (size_t i = 0; i < bank.size(); ++i)
        if (scene.getProperty("factory").toString() == Factory::bank[i].name)
          otherOrigin = int(i);
    }
    selected = -2;
    refresh();
  }
  void publish() {
    ValueTree scene("Comparison");
    scene.setProperty("editingB", sideB, nullptr);
    if (otherOrigin >= 0)
      scene.setProperty("factory", Factory::bank[otherOrigin].name, nullptr);
    for (size_t i = 0; i < params.size(); ++i)
      scene.setProperty(params[i]->paramID, other[i], nullptr);
    synth.pair.replace(scene, synth.state);
    synth.updateHostDisplay(
        AudioProcessor::ChangeDetails{}.withNonParameterStateChanged(true));
  }
  void endpoint() {
    auto *param = synth.state.getParameter("toneAB");
    float dest = sideB ? 1.f : 0.f;
    if (param->getValue() == dest)
      return;
    param->beginChangeGesture();
    param->setValueNotifyingHost(dest);
    param->endChangeGesture();
  }
  void apply(const Values &v) {
    endpoint();
    synth.sequences.recording.store(-1);
    for (size_t j = 0; j < v.size(); j++) {
      auto *p = params[j];
      if (p->getValue() == v[j])
        continue;
      p->beginChangeGesture();
      p->setValueNotifyingHost(v[j]);
      p->endChangeGesture();
    }
    bay.clearHistory();
    bay.refresh();
    selected = -2;
    refresh();
  }
  void load(int index) {
    if (index < 0 || index >= int(bank.size()))
      return;
    if (!synth.pair.valid.load())
      publish();
    origin = index;
    apply(bank[index]);
  }
  void swap() {
    auto outgoing = snapshot();
    std::swap(origin, otherOrigin);
    sideB = !sideB;
    other.swap(outgoing);
    publish();
    apply(outgoing);
    refresh();
    if (switched) switched();
  }
  void refresh() {
    if (generation != synth.stateGeneration.load()) {
      resetComparison();
      return;
    }
    int match = identify();
    if (match != selected) {
      selected = match;
      if (match >= 0)
        origin = match;
      selector.setSelectedId(match + 1, dontSendNotification);
      if (match < 0)
        selector.setText(origin >= 0
                             ? String(Factory::bank[origin].name) + "  *"
                             : String("Custom sound"),
                         dontSendNotification);
    }
    a.setToggleState(!sideB, dontSendNotification);
    b.setToggleState(sideB, dontSendNotification);
    copy.setButtonText(sideB ? "Copy B to A" : "Copy A to B");
    bool differs = false;
    for (size_t i = 0; i < params.size(); i++)
      if (std::abs(params[i]->getValue() - other[i]) > 1.e-6f) {
        differs = true;
        break;
      }
    copy.setEnabled(differs || !synth.pair.valid.load());
    tone.setEnabled(synth.pair.valid.load());
  }
  void resized() override {
    prev.setBounds(0, 3, 30, 30);
    selector.setBounds(34, 3, 238, 30);
    next.setBounds(276, 3, 30, 30);
    a.setBounds(324, 3, 32, 30);
    tone.setBounds(360, 3, 116, 30);
    b.setBounds(480, 3, 32, 30);
    copy.setBounds(518, 3, 112, 30);
  }
};
