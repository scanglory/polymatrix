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
const StringArray waveRows{"Direct",  "Atten 1", "Atten 2", "Atten 3",
                           "Route 1", "Route 2", "Route 3"};
const StringArray triggerRoutes{"Direct", "Route 1", "Route 2", "Route 3"};
String triggerRouteId(int i) { return "triggerRoute" + String(i); }
String clockRowId(int i) { return "clockRow" + String(i); }
String signalId(int i) { return "signal" + String(i); }
String signalName(int i) {
  const char *names[]{"LFO sync", "Step clock", "Step reset", "Run gate"};
  if (i < 4)
    return names[i];
  const char *suffix[]{" input", " control", " destination", " amount"};
  return "Route " + String(i / 4) + suffix[i % 4];
}
StringArray signalOptions(int i) {
  if (i == 0)
    return {"Free",       "Step gate", "Step clock", "Keys held",
            "Filter end", "Amp end",   "External L", "External R"};
  if (i < 4)
    return {i == 1   ? "Internal"
            : i == 2 ? "Off"
                     : "Run button",
            "External L", "External R"};
  if (i % 4 == 2) {
    auto a = cvTargets;
    a.add("Arp speed");
    return a;
  }
  auto a = cvSources;
  if (i % 4 == 1)
    a.set(0, "Off");
  a.addArray(StringArray{"Sample & hold", "Aux triangle", "Aux square",
                         "Step velocity", "Step pitch", "Step gate",
                         "Step clock", "Expression"});
  return a;
}
const StringArray utilityAudioChoices{
    "Off",   "Mixer 1", "Mixer 2", "Mixer 3", "Mixer 4", "Noise",
    "VCF 1", "VCF 2",   "VCA 1",   "VCA 2",   "Delay 1", "Delay 2"};
String utilityAudioId(int i) { return "utilityAudio" + String(i + 1); }
String utilityAudioName(int i) {
  return String(i < 3 ? "Attenuator " : "Route ") + String(i % 3 + 1) +
         " audio out";
}
const StringArray returnChoices{"Direct", "Mixer out", "VCF 1 out", "VCF 2 out",
                                "Delay L", "Delay R", "Euro L", "Euro R"};
String returnId(int i) { return "utilityReturn" + String(i); }
String returnName(int i) {
  return String(i < 6 ? "Attenuator " : "Route ") + String(i / 2 % 3 + 1) +
         (i % 2 ? " gain return" : " input return");
}

// Appended selector keeps both existing host choice ranges intact.
String linkId(int i) { return "utilityLink" + String(i); }
String linkName(int i) { return returnName(i).replace(" return", " link"); }
StringArray linkOptions(int i) {
  StringArray names{"Direct", "Clock Out", "Atten 1", "Atten 2", "Atten 3",
                    "Route 1", "Route 2", "Route 3"};
  if (i < 6) {
    auto extended = signalOptions(4);
    for (int j = cvSources.size(); j < extended.size(); ++j)
      names.add(extended[j]);
  }
  return names;
}
int linkSource(int choice) {
  return choice <= 7 ? ControlVoltage::clockPulse + choice - 1
                     : ControlVoltage::sampleHold + choice - 8;
}

// One menu, multiple parameters. The original normalized choice range stays intact
// for DAW automation. A return takes precedence until Direct is restored.
String multGateId(int i) { return "multGate" + String(i+1); }
const StringArray multGateChoices{"Off","Filter trigger","Amp trigger"};
String multTimingId(int i) { return "multTiming" + String(i+1); }
const StringArray multTimingChoices{"Off","LFO sync","Arp clock","Arp reset","Arp run","Delay sync"};
struct SourceMenu {
  ComboBox &box;
  int size, input = 0, tap = 0;
  ParameterAttachment direct, feedback;
  std::unique_ptr<ParameterAttachment> clockPatch;
  int row = 0, rowBase = 0;
  int timing = 0, timingBase = 0;
  std::unique_ptr<ParameterAttachment> timingPatch;
  void addLinks(State &s, int index, bool compact = false) {
    rowBase = box.getNumItems();
    box.addSectionHeading("Patch sources");
    auto names = linkOptions(index);
    if (compact)
      names = {"Direct","Clock","Att 1","Att 2","Att 3","Rt 1","Rt 2","Rt 3",
               "S & H","Tri","Sqr","Vel S","Pit S","Gate S","Clk S","Exp"};
    for (int i = 1; i < names.size(); ++i)
      box.addItem(names[i], rowBase + i);
    clockPatch = std::make_unique<ParameterAttachment>(*s.getParameter(linkId(index)),
        [this](float v) { row = int(v); refresh(); });
    clockPatch->sendInitialUpdate();
  }
  void addTriggers(State &s, int index) {
    rowBase=box.getNumItems();
    box.addSectionHeading("Envelope destinations");
    for(int i=1;i<multGateChoices.size();++i)
      box.addItem(multGateChoices[i],rowBase+i);
    clockPatch=std::make_unique<ParameterAttachment>(*s.getParameter(multGateId(index)),
        [this](float v) { row=int(v); refresh(); });
    clockPatch->sendInitialUpdate();
    timingBase=box.getNumItems();
    box.addSectionHeading("Timing destinations");
    for(int i=1;i<multTimingChoices.size();++i)
      box.addItem(multTimingChoices[i],timingBase+i);
    timingPatch=std::make_unique<ParameterAttachment>(*s.getParameter(multTimingId(index)),
        [this](float v) { timing=int(v); refresh(); });
    timingPatch->sendInitialUpdate();
  }
  void addClockRows(State &s, int index) {
    rowBase = box.getNumItems();
    box.addSectionHeading("Utilities");
    for (int i = 1; i < waveRows.size(); ++i)
      box.addItem(waveRows[i], rowBase + i);
    clockPatch = std::make_unique<ParameterAttachment>(*s.getParameter(clockRowId(index)),
        [this](float v) { row = int(v); refresh(); });
    clockPatch->sendInitialUpdate();
  }
  void refresh() {
    const int selected = timing ? timingBase + timing : row ? rowBase + row : tap ? size + tap : input + 1;
    if (box.getSelectedId() == selected) return;
    box.setSelectedId(selected, dontSendNotification);
    if (auto *parent = box.getParentComponent()) parent->repaint();
  }
  SourceMenu(ComboBox &menu, State &state, const String &id, const String &extra,
             const StringArray &options, String heading)
      : box(menu), size(menu.getNumItems()),
        direct(*state.getParameter(id), [this](float v) {
          input = int(v);
          refresh();
        }),
        feedback(*state.getParameter(extra), [this](float v) {
          tap = int(v);
          refresh();
        }) {
    box.addSectionHeading(heading);
    for (int i = 1; i < options.size(); ++i)
      box.addItem(options[i], size + i);
    direct.sendInitialUpdate();
    feedback.sendInitialUpdate();
    box.onChange = [this] {
      if (auto *parent = box.getParentComponent()) parent->repaint();
      const int choice = box.getSelectedId();
      if (timingPatch && choice > timingBase) {
        timingPatch->setValueAsCompleteGesture(float(choice - timingBase));
        return;
      }
      if (timingPatch && choice > 0)
        timingPatch->setValueAsCompleteGesture(0.f);
      if (clockPatch && choice > rowBase) {
        clockPatch->setValueAsCompleteGesture(float(choice - rowBase));
        return;
      }
      if (choice > size)
        feedback.setValueAsCompleteGesture(float(choice - size));
      else if (choice > 0) {
        direct.setValueAsCompleteGesture(float(choice - 1));
        feedback.setValueAsCompleteGesture(0.f);
      }
      if (clockPatch && choice > 0)
        clockPatch->setValueAsCompleteGesture(0.f);
    };
  }
  ~SourceMenu() { box.onChange = nullptr; }
};

inline StringArray pulseOptionsList() {
  StringArray options{"One step"};
  for (int n : PulseClock::resolutions)
    if (n)
      options.add(String(n) + " PPQN");
  return options;
}
const StringArray mirrorChoices{"Legacy CV", "Separate", "Keys to steps",
                                "Steps to keys", "Follow active"};
StringArray midiChannels() {
  StringArray result{"All"};
  for (int i = 1; i <= 16; ++i)
    result.add(String(i));
  return result;
}
String multWaveId(int i) { return "multWave" + String(i+1); }
const StringArray multWaveChoices{"Off","Osc 1 FM","Osc 1 PWM","Osc 2 FM","Osc 2 PWM",
                                  "Osc 3 FM","Osc 3 PWM","Osc 4 FM","Osc 4 PWM"};
String multId(int i) { return "multSocket" + String(i + 1); }
String multName(int i) {
  return "Mult " + String(i / 4 + 1) + " socket " + String(i % 4 + 1);
}
StringArray multChoices() {
  StringArray list{"Off", "Atten 1", "Atten 2", "Atten 3", "Route 1", "Route 2", "Route 3"};
  auto targets = signalOptions(6);
  for (int i = 1; i < targets.size(); ++i)
    list.add("CV " + targets[i]);
  for (int i = 1; i < utilityAudioChoices.size(); ++i)
    list.add("Audio " + utilityAudioChoices[i]);
  return list;
}
struct CVPanel final : Component {
  TextButton mult{"Mults"};
  std::array<ComboBox, 8> socket;
  bool firstTapped() const {
    for (auto &box : socket)
      if (box.getSelectedId() == 2)
        return true;
    return false;
  }
  bool firstToOsc = false;
  ComboBox pulseMode, mirror, channel;
  std::array<ComboBox, 6> audio;
  std::array<ComboBox, 14> menus;
  std::array<PanelDial, 6> amount;
  std::array<ComboBox, 16> signal;
  TextButton page{"More routes"}, quality{"4x audio"};
  TextButton cutoffLink{"Link cutoff CV"};
  std::unique_ptr<State::ButtonAttachment> qualityLink, cutoffAttachment;
  void showRoutes(bool more) {
    const bool split = mult.getToggleState();
    for (auto &box : socket)
      box.setVisible(split);
    page.setVisible(!split);
    mult.setButtonText(split ? "Back" : "Mults");
    if (split) {
      for (Component *c : getChildren())
        if (c != &mult && c != &quality)
          c->setVisible(false);
      for (auto &box : socket)
        box.setVisible(true);
      repaint();
      return;
    }
    pulseMode.setVisible(more);
    mirror.setVisible(more);
    channel.setVisible(!more);
    cutoffLink.setVisible(!more);
    page.setButtonText(more ? "Attenuators" : "More routes");
    for (int i = 0; i < 14; i++)
      menus[i].setVisible(!more && (i < 2 || (i - 2) % 4 != 3));
    for (int i = 0; i < 16; i++)
      signal[i].setVisible(more && (i < 4 || i % 4 != 3));
    for (int i = 0; i < 6; i++)
      amount[i].setVisible((i >= 3) == more);
    for (int i = 0; i < 6; ++i)
      audio[i].setVisible((i >= 3) == more);
    repaint();
  }
  std::vector<std::unique_ptr<State::SliderAttachment>> sliders;
  std::vector<std::unique_ptr<State::ComboBoxAttachment>> combos;
  std::vector<std::unique_ptr<SourceMenu>> sources;
  String rowHelp(int row) const {
    const int i = row < 3 ? 2 + 4 * row : 4 * (row - 2);
    const auto* boxes = row < 3 ? menus.data() : signal.data();
    const auto target = boxes[i + 2].getText();
    const auto gain = boxes[i + 1].getText();
    const auto out = audio[row].getText();
    String text = boxes[i].getText();
    if (gain.isNotEmpty() && gain != "Off") text += " × " + gain;
    text += " → " + target;
    if (target.startsWith("Cutoff")) text += ". Sweep filter brightness.";
    else if (target.startsWith("VCA")) text += ". Change loudness for swells or rhythmic gating.";
    else if (target.startsWith("Pitch")) text += ". Bend oscillator pitch for vibrato or FM.";
    else if (target.startsWith("Time")) text += ". Move delay time for pitch bends in the repeats.";
    else if (target.startsWith("Feedback")) text += ". Change how long echoes repeat.";
    else if (target == "Env amount") text += ". Change the depth of the filter sweep.";
    else if (target == "Delay mix") text += ". Bring echoes forward or fade them away.";
    else if (target == "Arp speed") text += ". Change the pace of the pattern.";
    else if (target.endsWith("rate")) text += ". Speed up or slow down modulation.";
    else text += ". Choose a destination to send control voltage.";
    if (out.isNotEmpty() && out != "Off") text += " Audio also feeds " + out + ".";
    return text + " Negative amount inverts the signal.";
  }
  CVPanel(State &s) {
    addAndMakeVisible(mult);
    mult.setClickingTogglesState(true);
    mult.setTitle("Parallel audio and CV connections");
    mult.onClick = [this] { showRoutes(page.getToggleState()); };
    auto choices = multChoices();
    for (int i = 0; i < 8; ++i) {
      auto &box = socket[i];
      addChildComponent(box);
      box.setTitle(multName(i));
      for (int j = 0; j < choices.size(); ++j) {
        if (j == 1) box.addSectionHeading("Sources");
        if (j == 7) box.addSectionHeading("CV destinations");
        if (j == ControlVoltage::audioBase + 1) box.addSectionHeading("Audio destinations");
        box.addItem(choices[j], j + 1);
      }
      sources.push_back(std::make_unique<SourceMenu>(box,s,multId(i),multWaveId(i),
                                                    multWaveChoices,"Oscillator destinations"));
      sources.back()->addTriggers(s,i);
      box.setTooltip("A source on this mult replaces the selected timing, trigger, FM or PWM input. Remove the source to restore the previous input.");
    }
    addAndMakeVisible(mirror);
    mirror.setTitle("Keyboard and pattern CV mirroring");
    mirror.setTooltip("Keys feed stopped patterns. Running patterns can feed keys. Follow active does both.");
    mirror.addItemList(mirrorChoices, 1);
    combos.push_back(std::make_unique<State::ComboBoxAttachment>(
        s, "cvMirror", mirror));
    addAndMakeVisible(channel);
    channel.setTitle("MIDI input channel");
    channel.addItemList(midiChannels(), 1);
    combos.push_back(std::make_unique<State::ComboBoxAttachment>(
        s, "inputChannel", channel));
    addAndMakeVisible(pulseMode);
    pulseMode.setTitle("Clock input pulses per quarter note");
    pulseMode.addItemList(pulseOptionsList(), 1);
    combos.push_back(std::make_unique<State::ComboBoxAttachment>(
        s, "clockPPQN", pulseMode));
    addAndMakeVisible(cutoffLink);
    cutoffLink.setClickingTogglesState(true);
    cutoffLink.setTitle("Feed Cutoff 1 to unpatched Cutoff 2");
    cutoffLink.setTooltip("Cutoff 1 controls both filters until Cutoff 2 is patched.");
    cutoffAttachment = std::make_unique<State::ButtonAttachment>(
        s, "linkCutoff", cutoffLink);
    addAndMakeVisible(quality);
    quality.setClickingTogglesState(true);
    quality.setTitle("Utility audio oversampling");
    qualityLink = std::make_unique<State::ButtonAttachment>(
        s, "utilityOversampling", quality);
    addAndMakeVisible(page);
    page.setClickingTogglesState(true);
    page.onClick = [this] { showRoutes(page.getToggleState()); };
    for (int n = 0; n < 30; n++) {
      bool more = n >= 14;
      int i = more ? n - 14 : n;
      String name = more ? signalName(i) : cvName(i),
             id = more ? signalId(i) : cvId(i);
      if (more ? (i >= 4 && i % 4 == 3) : (i >= 2 && (i - 2) % 4 == 3)) {
        auto &k = amount[more ? 2 + i / 4 : (i - 2) / 4];
        addAndMakeVisible(k);
        k.setTitle(name);
        const int row = more ? 2 + i / 4 : (i - 2) / 4;
        k.routeTip = [this, row] { return rowHelp(row); };
        k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle(Slider::TextBoxRight, false, 66, 23);
        k.setColour(Slider::rotarySliderFillColourId, gold);
        k.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        k.setColour(Slider::textBoxBackgroundColourId, base);
        sliders.push_back(std::make_unique<State::SliderAttachment>(s, id, k));
        k.textFromValueFunction = [](double x) {
          return String(std::abs(x) < .0005 ? 0. : x * 100, 1) + "%";
        };
        k.valueFromTextFunction = [](String x) {
          return x.getDoubleValue() / 100;
        };
        k.setDoubleClickReturnValue(true, 0);
        k.updateText();
      } else {
        auto &m = more ? signal[i] : menus[i];
        m.setTitle(name);
        m.addItemList(more ? signalOptions(i) : cvOptions(i), 1);
        addAndMakeVisible(m);
        int field = i - (more ? 4 : 2);
        if (!more && i < 2) {
          sources.push_back(std::make_unique<SourceMenu>(
              m, s, id, triggerRouteId(i), triggerRoutes, "More routes"));
        } else if (more && i < 4) {
          sources.push_back(std::make_unique<SourceMenu>(m, s, id, clockRowId(i), waveRows, "Utilities"));
        } else if (field >= 0 && field % 4 < 2) {
          int index = (more ? 6 : 0) + 2 * (field / 4) + field % 4;
          sources.push_back(std::make_unique<SourceMenu>(m, s, id, returnId(index), returnChoices, "Returns"));
          sources.back()->addLinks(s, index);
        } else {
          combos.push_back(std::make_unique<State::ComboBoxAttachment>(s, id, m));
          m.onChange = [this] { repaint(); };
        }
      }
    }
    for (int i = 0; i < 6; ++i) {
      auto &box = audio[i];
      addAndMakeVisible(box);
      box.setTitle(utilityAudioName(i));
      box.addItemList(utilityAudioChoices, 1);
      combos.push_back(std::make_unique<State::ComboBoxAttachment>(
          s, utilityAudioId(i), box));
      box.onChange = [this] { repaint(); };
    }
    showRoutes(false);
  }
  void resized() override {
    channel.setBounds(105, 242, 93, 32);
    mirror.setBounds(268, 242, 143, 32);
    pulseMode.setBounds(476, 242, 127, 32);
    cutoffLink.setBounds(486, 242, 116, 32);
    quality.setBounds(613, 242, 127, 32);
    page.setBounds(746, 242, 109, 32);
    mult.setBounds(861, 242, 72, 32);
    for (int i = 0; i < 8; ++i)
      socket[i].setBounds(116 + 203 * (i % 4), 53 + 107 * (i / 4), 190, 34);
    for (int i = 0; i < 4; i++)
      signal[i].setBounds(16, 32 + i * 65, 185, 33);
    menus[0].setBounds(19, 80, 179, 34);
    menus[1].setBounds(19, 171, 179, 34);
    for (int i = 0; i < 3; i++) {
      int j = 2 + i * 4, y = 54 + i * 64;
      menus[j].setBounds(257, y, 137, 33);
      menus[j + 1].setBounds(400, y, 137, 33);
      amount[i].setBounds(540, y - 14, 122, 60);
      menus[j + 2].setBounds(666, y, 128, 33);
      for (int k = 0; k < 3; k++)
        signal[4 + 4 * i + k].setBounds(menus[j + k].getBounds());
      audio[i].setBounds(800, y, 128, 33);
      audio[i + 3].setBounds(audio[i].getBounds());
      amount[i + 3].setBounds(amount[i].getBounds());
    }
  }
  void paint(Graphics &g) override {

    auto label = [&](String t, int x, int y, int w, Colour c) {
      g.setColour(c);
      g.setFont(FontOptions(14, Font::bold));
      g.drawText(t, x, y, w, 24, Justification::centred);
    };
    if (mult.getToggleState()) {
      for (int group = 0; group < 2; ++group) {
        int top = 107 * group;
        faceplate(g, {0, float(top), 940, 103});
        label("MULT " + String(group + 1), 0, top + 57, 112, gold);
        int inputs = 0, outputs = 0;
        for (int j = 0; j < 4; ++j) {
          auto &box = socket[group * 4 + j];
          int id = box.getSelectedId() - 1;
          bool source = id > 0 && id <= 6;
          inputs += source;
          outputs += id > 6;
          label(id <= 0 ? "SOCKET " + String(j + 1) : source ? "SOURCE" : "DESTINATION",
                box.getX(), top + 20, box.getWidth(), source ? gold : id > 6 ? mint : ink);
        }
        label(!inputs ? "No source" : !outputs ? "No output" : "Linked",
              0, top + 20, 112, inputs && outputs ? mint : ink);
      }
      label("Choose a source and up to three destinations. Multiple sources sum.", 0, 246, 600, ink);
      return;
    }
    faceplate(g, {0, 0, 217, 286});
    faceplate(g, {225, 0, 715, 286});
    bool more = page.getToggleState();
    if (more) {
      for (int i = 0; i < 4; i++)
        label(signalName(i), 0, 7 + i * 65, 217, mint);
    } else {
      label("ENVELOPE GATES", 0, 10, 217, mint);
      for(int i=0;i<2;++i) {
        int groups=0;
        for(int group=0;group<2;++group) {
          bool driven=false,linked=false;
          for(int j=4*group;j<4*group+4;++j) {
            int id=socket[j].getSelectedId()-1;
            driven |= id>0 && id<=ControlVoltage::rows;
            linked |= id==ControlVoltage::gateBase+1+i;
          }
          if (driven && linked) groups|=1<<group;
        }
        label(cvName(i),0,49+91*i,217,ink);
        String status=groups==3 ? "Mult 1 + 2 active" : groups==2 ? "Mult 2 active" :
                      groups==1 ? "Mult 1 active" : menus[i].getSelectedId()==3+i ?
                      (i ? "Amp loop" : "Filter loop") : "";
        label(status,0,114+91*i,217,mint);
      }
      label("MIDI IN", 10, 246, 90, mint);
    }
    label("INPUT", 257, 10, 137, gold);
    label("GAIN CV", 400, 10, 137, gold);
    label("AMOUNT", 540, 10, 122, gold);
    label("CV OUT", 666, 10, 128, gold);
    label("AUDIO OUT", 800, 10, 128, mint);
    for (int i = 0; i < 3; i++)
      label(String(i + 1), 227, 59 + 64 * i, 29, gold);
    if (more) {
      label("CV", 228, 246, 39, mint);
      label("Clock", 412, 246, 63, mint);
      return;
    }
    bool sum = !firstTapped() && !firstToOsc && audio[0].getSelectedId() == 1 && menus[4].getSelectedId() == 1 &&
               menus[0].getSelectedId() != 9 && menus[1].getSelectedId() != 9;
    label(sum ? "Attenuator 1 feeds 2" : "Attenuator 1 independent", 234, 248,
          252, mint);
  }
};
