#include "Ember.h"
#include "MidiBridge.h"
#include "PatchPanel.h"
using namespace juce;
namespace {
using State = AudioProcessorValueTreeState;
constexpr const char *ids[] = {"cutoff", "res",     "space", "drive",
                               "attack", "release", "wet",   "feedback",
                               "wave",   "voices",  "ember"};
constexpr const char *names[] = {"Cutoff", "Resonance", "Spacing", "Drive",
                                 "Attack", "Release",   "Delay",   "Feedback",
                                 "Wave",   "Voice mode"};
const StringArray waves{"Saw", "Square", "Triangle", "Sine", "Pulse"},
    modes{"Mono", "Duo", "Four notes"};
String routeId(int k) {
  return "patch_" + String(k / 12) + "_" + String(k % 12);
}
const StringArray shapes{"Global",   "Saw",  "Square",
                         "Triangle", "Sine", "Pulse"};
const StringArray ranges{"32 ft", "16 ft", "8 ft", "4 ft", "2 ft"};
String osc(int i) { return "osc" + String(i + 1); }
struct Detail {
  const char *id, *label;
  float lo, hi, initial, skew;
};
constexpr Detail details[] = {
    {"filterAttack", "Filter attack", 2, 3000, 25, .25f},
    {"filterDecay", "Filter decay", 2, 5000, 350, .3f},
    {"filterSustain", "Filter sustain", 0, 1, .25f, 1},
    {"filterRelease", "Filter release", 2, 5000, 200, .3f},
    {"envDepth", "Filter amount", -6, 6, 0, 1},
    {"attack", "Amp attack", 2, 3000, 8, .25f},
    {"ampDecay", "Amp decay", 2, 5000, 150, .3f},
    {"ampSustain", "Amp sustain", 0, 1, .76f, 1},
    {"release", "Amp release", 2, 5000, 180, .3f},
    {"noise", "Noise", 0, 1, 0, 1}};
#include "FlowPanel.h"
const char *const syncIds[] = {"syncEnable", "sync12", "sync23", "sync34"};
const char *const syncLabels[] = {"Hard sync", "Sync 1 to 2", "Sync 2 to 3",
                                  "Sync 3 to 4"};
State::ParameterLayout parameters() {
  State::ParameterLayout result;
  auto add = [&](int i, float lo, float hi, float v, float skew = 1.f) {
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{ids[i], 1}, names[i],
        NormalisableRange<float>(lo, hi, 0, skew), v));
  };
  add(0, 40, 18000, 2000, .3f);
  add(1, 0, 1, .3f);
  add(2, -3, 3, .35f);
  add(3, .1f, 8, 1, .5f);
  add(4, 2, 3000, 8, .25f);
  add(5, 2, 5000, 180, .3f);
  add(6, 0, 1, 0);
  add(7, 0, .92f, .45f);
  result.add(std::make_unique<AudioParameterChoice>(ParameterID{ids[8], 1},
                                                    names[8], waves, 0));
  result.add(std::make_unique<AudioParameterChoice>(ParameterID{ids[9], 1},
                                                    names[9], modes, 2));
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"ember", 1},
                                                  "Ember", false));
  for (int k = 0; k < 72; ++k) {
    String title = String(Matrix::sources[k / 12].data()) + " to " +
                   String(Matrix::targets[k % 12].data());
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{routeId(k), 2}, title, NormalisableRange<float>(-1, 1),
        0.f));
  }
  for (int i = 0; i < 4; ++i) {
    String title = "Osc " + String(i + 1);
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{osc(i) + "Shape", 3}, title + " waveform", shapes, 0));
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{osc(i) + "Range", 3}, title + " range", ranges, 2));
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{osc(i) + "Tune", 3}, title + " tune",
        NormalisableRange<float>(-1200, 1200, 1), 0));
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{osc(i) + "Level", 3}, title + " level", 0.f, 1.f, 1.f));
  }
  for (auto &d : details)
    if (String(d.id) != "attack" && String(d.id) != "release")
      result.add(std::make_unique<AudioParameterFloat>(
          ParameterID{d.id, 3}, d.label,
          NormalisableRange<float>(d.lo, d.hi, 0, d.skew), d.initial));
  for (auto &d : flowDials)
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{d.id, 4}, d.label,
        NormalisableRange<float>(d.lo, d.hi, 0, d.skew), d.initial));
  for (auto &m : flowMenus)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{m.id, 4}, m.name, m.items, m.initial));
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"legatoGlide", 4},
                                                  "Legato glide", false));
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"extended", 4},
                                                  "10 s envelopes", false));
  for (int i = 0; i < 4; i++)
    result.add(std::make_unique<AudioParameterBool>(ParameterID{syncIds[i], 5},
                                                    syncLabels[i], false));
  return result;
}
class Instrument final : public AudioProcessor {
public:
  State state{*this, nullptr, "Bentriarch", parameters()};
  std::array<std::atomic<float> *, 11> p{};
  std::array<std::atomic<float> *, 72> cables{};
  std::array<std::array<std::atomic<float> *, 4>, 4> bank{};
  std::array<std::atomic<float> *, 10> env{};
  std::array<std::atomic<float> *, 9> dial{};
  std::array<std::atomic<float> *, 6> mode{};
  std::array<std::atomic<float> *, 4> syncParams{};
  std::atomic<float> *legato = nullptr;
  std::atomic<float> *extended = nullptr;
  std::atomic<int> clockMs{0};
  std::unique_ptr<Engine> engine;
  MidiBridge bridge;
  std::atomic<int> meter{0};
  Instrument()
      : AudioProcessor(BusesProperties().withOutput(
            "Stereo", AudioChannelSet::stereo(), true)) {
    for (int i = 0; i < 9; i++)
      dial[i] = state.getRawParameterValue(flowDials[i].id);
    for (int i = 0; i < 6; i++)
      mode[i] = state.getRawParameterValue(flowMenus[i].id);
    for (int i = 0; i < 4; i++)
      syncParams[i] = state.getRawParameterValue(syncIds[i]);
    extended = state.getRawParameterValue("extended");
    legato = state.getRawParameterValue("legatoGlide");
    for (int i = 0; i < 4; ++i) {
      int j = 0;
      for (auto suffix : {"Shape", "Range", "Tune", "Level"})
        bank[i][j++] = state.getRawParameterValue(osc(i) + suffix);
    }
    for (int i = 0; i < 10; ++i)
      env[i] = state.getRawParameterValue(details[i].id);
    for (size_t i = 0; i < p.size(); ++i)
      p[i] = state.getRawParameterValue(ids[i]);
    for (int k = 0; k < 72; ++k)
      cables[k] = state.getRawParameterValue(routeId(k));
  }
  const String getName() const override { return "Bentriarch"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 36; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const String getProgramName(int) override { return "Bentriarch"; }
  void changeProgramName(int, const String &) override {}
  bool hasEditor() const override { return true; }
  AudioProcessorEditor *createEditor() override;
  bool isBusesLayoutSupported(const BusesLayout &l) const override {
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo() &&
           l.getMainInputChannelSet().isDisabled();
  }
  void prepareToPlay(double rate, int) override {
    engine = std::make_unique<Engine>(rate, .155f);
    engine->amp.curved = engine->contour.curved = true;
    engine->candidate = 1;
    engine->factor = 4;
    bridge.release(*engine);
  }
  void releaseResources() override { engine.reset(); }
  void getStateInformation(MemoryBlock &data) override {
    if (auto xml = state.copyState().createXml())
      copyXmlToBinary(*xml, data);
  }
  void setStateInformation(const void *data, int size) override {
    if (auto xml = getXmlFromBinary(data, size))
      if (xml->hasTagName(state.state.getType())) {
        auto tree = ValueTree::fromXml(*xml);
        // Older state chunks omit new controls. Never inherit a previous Drone.
        for (auto *param : getParameters()) {
          if (auto *v = dynamic_cast<RangedAudioParameter *>(param);
              v && !tree.getChildWithProperty("id", v->paramID).isValid())
            tree.appendChild(
                ValueTree("PARAM", {{"id", v->paramID},
                                    {"value", v->convertFrom0to1(
                                                  v->getDefaultValue())}}),
                nullptr);
        }
        state.replaceState(tree);
      }
  }
  float depth(int k) const noexcept {
    return std::round(cables[k]->load(std::memory_order_relaxed) * 1000.f) /
           1000.f;
  }
  void processBlock(AudioBuffer<float> &buffer, MidiBuffer &midi) override {
    ScopedNoDenormals nd;
    buffer.clear();
    if (!engine || buffer.getNumChannels() < 2) {
      midi.clear();
      return;
    }
    auto &e = *engine;
    auto val = [&](int i) { return p[i]->load(std::memory_order_relaxed); };
    for (int k = 0; k < 72; ++k)
      e.matrix.depth[k / 12][k % 12] = depth(k);
    const float spacingOffset = e.matrix.depth[1][7],
                driveOffset = e.matrix.depth[2][5];
    applyEmber(e, val(10) > .5f);
    e.matrix.depth[1][7] =
        std::clamp(e.matrix.depth[1][7] + spacingOffset, -1.f, 1.f);
    e.matrix.depth[2][5] =
        std::clamp(e.matrix.depth[2][5] + driveOffset, -1.f, 1.f);
    bool enabled = syncParams[0]->load() > .5f;
    for (int i = 0; i < 3; i++)
      e.hardSync[i] = enabled && syncParams[i + 1]->load() > .5f;
    e.route = int(mode[0]->load());
    e.res2 = mode[1]->load() > 0 ? dial[0]->load() : -1;
    e.tracking = dial[1]->load();
    e.vcaMode = int(mode[2]->load());
    e.multiTrigger = mode[3]->load() > 0;
    e.glideMs = dial[3]->load();
    e.legatoGlide = legato->load() > .5f;
    e.detune = dial[4]->load();
    e.volume = dial[5]->load();
    e.timeMs = dial[6]->load();
    e.spacingMs = dial[7]->load();
    e.depthMs = dial[8]->load();
    int division = int(mode[4]->load()), sync = 0;
    if (division > 0 && division < int(std::size(beats)))
      if (auto *head = getPlayHead())
        if (auto pos = head->getPosition())
          if (auto bpm = pos->getBpm();
              bpm && *bpm > 0 && std::isfinite(*bpm)) {
            e.timeMs =
                std::clamp(float(60000. * beats[division] / *bpm), 35.f, 780.f);
            sync = int(std::round(e.timeMs));
          }
    clockMs.store(sync);
    int path = int(mode[5]->load());
    if (path)
      e.pingPong = path == 2;
    e.cutoff = val(0);
    e.res = val(1);
    e.spacing = val(2);
    e.drive = val(3);
    for (int i = 0; i < 4; ++i) {
      auto &row = bank[i];
      e.oscillatorWave[i] = int(row[0]->load()) - 1;
      e.cents[i] +=
          dial[2]->load() + 1200.f * (row[1]->load() - 2.f) + row[2]->load();
      e.gain[i] *= row[3]->load();
    }
    const bool longTimes = extended->load() > .5f;
    auto seconds = [&](int i) {
      return float(envelopeMs(env[i]->load(), details[i].hi, longTimes)) *
             .001f;
    };
    auto setEnvelope = [&](Engine::ADSR &a, int index) {
      a.attack = seconds(index);
      a.decay = seconds(index + 1);
      a.sustain = env[index + 2]->load();
      a.release = seconds(index + 3);
    };
    setEnvelope(e.contour, 0);
    setEnvelope(e.amp, 5);
    e.envAmount += env[4]->load();
    e.noise = env[9]->load();
    e.delay = val(6);
    e.feedback = val(7);
    e.wave = int(val(8));
    int voices = 1 << std::clamp(int(val(9)), 0, 2);
    if (e.voiceLimit() != voices)
      e.setVoices(voices);
    bridge.drain(e);
    auto *l = buffer.getWritePointer(0);
    auto *r = buffer.getWritePointer(1);
    int pos = 0;
    float peak = 0;
    auto render = [&](int end) {
      while (pos < end) {
        auto x = e.tick();
        l[pos] = .35f * x[0];
        r[pos] = .35f * x[1];
        peak = std::max({peak, std::abs(l[pos]), std::abs(r[pos])});
        ++pos;
      }
    };
    for (auto event : midi) {
      if (event.numBytes != 3)
        continue;
      auto type = event.data[0] & 240;
      int key = event.data[1];
      if (type != 128 && type != 144 && type != 224 &&
          !(type == 176 && (key == 1 || key == 64 || key == 120 || key == 123)))
        continue;
      render(std::clamp(event.samplePosition, 0, buffer.getNumSamples()));
      bridge.handleIncomingMidiMessage(nullptr, event.getMessage());
      bridge.drain(e);
    }
    render(buffer.getNumSamples());
    midi.clear();
    meter.store(int(peak * 10000));
  }
};
#include "SoundPanel.h"
struct Editor final : AudioProcessorEditor,
                      private MidiKeyboardState::Listener,
                      private Timer {
  Instrument &synth;
  Skin skin;
  PatchPanel bay;
  TextButton studio{"Patch"}, sound{"Sound"}, flow{"Flow"};
  FlowPanel routing;
  SoundPanel controls;
  MidiKeyboardState state;
  Keys keys{state};
  std::array<Slider, 8> knobs;
  ComboBox wave, voices;
  ToggleButton ember{"Ember"};
  std::unique_ptr<State::ButtonAttachment> emberBind;
  std::array<std::unique_ptr<State::SliderAttachment>, 8> bindings;
  std::unique_ptr<State::ComboBoxAttachment> waveBind, voiceBind;
  bool longTimes = false;
  float peak = 0;
  Editor(Instrument &s)
      : AudioProcessorEditor(s), synth(s), routing(s.state),
        controls(s.state, s.extended) {
    setLookAndFeel(&skin);
    state.addListener(this);
    addAndMakeVisible(keys);
    addChildComponent(bay);
    addAndMakeVisible(studio);
    addChildComponent(controls);
    addAndMakeVisible(sound);
    addChildComponent(routing);
    addAndMakeVisible(flow);
    for (auto *button : {&studio, &sound, &flow}) {
      button->setClickingTogglesState(true);
      button->onClick = [this, button] {
        for (auto *other : {&studio, &sound, &flow})
          if (other != button)
            other->setToggleState(false, dontSendNotification);
        routing.setVisible(flow.getToggleState());
        bay.setVisible(studio.getToggleState());
        controls.setVisible(sound.getToggleState());
        bay.refresh();
        setSize(960, button->getToggleState() ? 704 : 410);
      };
    }
    bay.read = [this](int k) { return synth.depth(k); };
    bay.write = [this](int k, float v) {
      auto *param = synth.state.getParameter(routeId(k));
      param->setValueNotifyingHost(param->convertTo0to1(v));
    };
    bay.gesture = [this](int k, bool begin) {
      auto *param = synth.state.getParameter(routeId(k));
      if (begin)
        param->beginChangeGesture();
      else
        param->endChangeGesture();
    };
    addAndMakeVisible(ember);
    emberBind =
        std::make_unique<State::ButtonAttachment>(s.state, "ember", ember);
    addAndMakeVisible(wave);
    addAndMakeVisible(voices);
    wave.addItemList(waves, 1);
    voices.addItemList(modes, 1);
    wave.setTitle("Waveform");
    voices.setTitle("Voice mode");
    waveBind =
        std::make_unique<State::ComboBoxAttachment>(s.state, ids[8], wave);
    voiceBind =
        std::make_unique<State::ComboBoxAttachment>(s.state, ids[9], voices);
    for (int i = 0; i < 8; ++i) {
      auto &k = knobs[i];
      addAndMakeVisible(k);
      k.setTitle(names[i]);
      k.setName(names[i]);
      k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
      k.setTextBoxStyle(Slider::TextBoxBelow, true, 104, 22);
      k.setColour(Slider::rotarySliderFillColourId, i < 3   ? mint
                                                    : i < 6 ? gold
                                                            : coral);
      bindings[i] =
          std::make_unique<State::SliderAttachment>(s.state, ids[i], k);
      k.textFromValueFunction = [this, i](double v) {
        if (i == 0)
          return String(v, 0) + " Hz";
        if (i == 4 || i == 5)
          return String(envelopeMs(v, i == 4 ? 3000 : 5000,
                                   synth.extended->load() > .5f),
                        0) +
                 " ms";
        if (i == 2)
          return String(v, 2) + " oct";
        if (i == 3)
          return String(v, 2) + "x";
        return String(v * 100, 0) + "%";
      };
      k.updateText();
    }
    setSize(960, 410);
    startTimerHz(30);
  }
  ~Editor() override {
    stopTimer();
    state.allNotesOff(1);
    state.removeListener(this);
    setLookAndFeel(nullptr);
  }
  void timerCallback() override {
    peak = std::max(.84f * peak, synth.meter.load() * .0001f);
    bay.refresh();
    if (longTimes != (synth.extended->load() > .5f)) {
      longTimes = !longTimes;
      knobs[4].updateText();
      knobs[5].updateText();
      for (auto &k : controls.knobs)
        k.updateText();
    }
    if (routing.isVisible())
      routing.update(synth.clockMs.load());
    repaint(800, 0, 160, 65);
  }
  void handleNoteOn(MidiKeyboardState *, int, int n, float v) override {
    synth.bridge.handleIncomingMidiMessage(nullptr,
                                           MidiMessage::noteOn(1, n, v));
  }
  void handleNoteOff(MidiKeyboardState *, int, int n, float) override {
    synth.bridge.handleIncomingMidiMessage(nullptr, MidiMessage::noteOff(1, n));
  }
  void resized() override {
    bay.setBounds(10, 236, 940, 286);
    controls.setBounds(bay.getBounds());
    routing.setBounds(bay.getBounds());
    flow.setBounds(665, 16, 64, 34);
    sound.setBounds(588, 16, 72, 34);
    studio.setBounds(734, 16, 68, 34);
    ember.setBounds(492, 16, 90, 34);
    wave.setBounds(205, 16, 128, 34);
    voices.setBounds(342, 16, 138, 34);
    for (int i = 0; i < 8; ++i)
      knobs[i].setBounds(16 + 116 * i, 106, 116, 112);
    keys.setBounds(16, getHeight() - 166, 928, 150);
    keys.setKeyWidth(32);
  }
  void paint(Graphics &g) override {
    g.fillAll(base);
    faceplate(g, {10, 66, 940, 162});
    g.setColour(gold);
    g.fillRoundedRectangle(20, 17, 5, 31, 2);
    g.setColour(ink);
    g.setFont(FontOptions(29, Font::bold));
    g.drawText("Bentriarch", 38, 8, 210, 48, Justification::centredLeft);
    g.setFont(FontOptions(15, Font::bold));
    for (int i = 0; i < 8; ++i) {
      g.setColour(knobs[i].findColour(Slider::rotarySliderFillColourId));
      g.drawText(names[i], 16 + i * 116, 78, 116, 26, Justification::centred);
    }
    g.setColour(ink);
    g.drawText("Out", 807, 16, 35, 34, Justification::centredLeft);
    float level = 1 + Decibels::gainToDecibels(peak, -60.f) / 60;
    for (int i = 0; i < 15; ++i) {
      g.setColour(i < level * 15 ? (i > 12 ? coral : mint) : panel);
      g.fillRect(839 + i * 7, 25, 5, 16);
    }
  }
};
AudioProcessorEditor *Instrument::createEditor() { return new Editor(*this); }
} // namespace
AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new Instrument(); }
