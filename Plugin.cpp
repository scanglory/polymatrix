#include "Controls.h"
#include "Ember.h"
#include "MidiBridge.h"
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
  return result;
}
class Instrument final : public AudioProcessor {
public:
  State state{*this, nullptr, "Bentriarch", parameters()};
  std::array<std::atomic<float> *, 11> p{};
  std::unique_ptr<Engine> engine;
  MidiBridge bridge;
  std::atomic<int> meter{0};
  Instrument()
      : AudioProcessor(BusesProperties().withOutput(
            "Stereo", AudioChannelSet::stereo(), true)) {
    for (size_t i = 0; i < p.size(); ++i)
      p[i] = state.getRawParameterValue(ids[i]);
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
      if (xml->hasTagName(state.state.getType()))
        state.replaceState(ValueTree::fromXml(*xml));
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
    applyEmber(e, val(10) > .5f);
    e.cutoff = val(0);
    e.res = val(1);
    e.spacing = val(2);
    e.drive = val(3);
    e.amp.attack = val(4) * .001f;
    e.amp.release = val(5) * .001f;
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
struct Editor final : AudioProcessorEditor,
                      private MidiKeyboardState::Listener,
                      private Timer {
  Instrument &synth;
  Skin skin;
  MidiKeyboardState state;
  Keys keys{state};
  std::array<Slider, 8> knobs;
  ComboBox wave, voices;
  ToggleButton ember{"Ember"};
  std::unique_ptr<State::ButtonAttachment> emberBind;
  std::array<std::unique_ptr<State::SliderAttachment>, 8> bindings;
  std::unique_ptr<State::ComboBoxAttachment> waveBind, voiceBind;
  float peak = 0;
  Editor(Instrument &s) : AudioProcessorEditor(s), synth(s) {
    setLookAndFeel(&skin);
    state.addListener(this);
    addAndMakeVisible(keys);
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
      k.textFromValueFunction = [i](double v) {
        if (i == 0)
          return String(v, 0) + " Hz";
        if (i == 4 || i == 5)
          return String(v, 0) + " ms";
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
    repaint(740, 0, 220, 65);
  }
  void handleNoteOn(MidiKeyboardState *, int, int n, float v) override {
    synth.bridge.handleIncomingMidiMessage(nullptr,
                                           MidiMessage::noteOn(1, n, v));
  }
  void handleNoteOff(MidiKeyboardState *, int, int n, float) override {
    synth.bridge.handleIncomingMidiMessage(nullptr, MidiMessage::noteOff(1, n));
  }
  void resized() override {
    ember.setBounds(595, 16, 106, 34);
    wave.setBounds(260, 16, 148, 34);
    voices.setBounds(420, 16, 148, 34);
    for (int i = 0; i < 8; ++i)
      knobs[i].setBounds(16 + 116 * i, 106, 116, 112);
    keys.setBounds(16, 244, 928, 150);
    keys.setKeyWidth(32);
  }
  void paint(Graphics &g) override {
    g.fillAll(base);
    g.setColour(panel);
    g.fillRoundedRectangle(10, 66, 940, 162, 9);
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
    g.drawText("Output", 708, 16, 68, 34, Justification::centredLeft);
    float level = 1 + Decibels::gainToDecibels(peak, -60.f) / 60;
    for (int i = 0; i < 24; ++i) {
      g.setColour(i < level * 24 ? (i > 20 ? coral : mint) : panel);
      g.fillRect(776 + i * 7, 25, 5, 16);
    }
  }
};
AudioProcessorEditor *Instrument::createEditor() { return new Editor(*this); }
} // namespace
AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new Instrument(); }
