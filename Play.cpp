#include "AudioHost.h"
#include <iostream>
#include <juce_audio_utils/juce_audio_utils.h>
using namespace juce;

namespace {
const Colour base(0xff171a1f), panel(0xff242830), ink(0xfff0eee8),
    gold(0xffd9a441), mint(0xff6ca89a), violet(0xffa58bc8), coral(0xffd47c67);
struct Skin final : LookAndFeel_V4 {
  Skin() {
    setColour(ComboBox::backgroundColourId, base);
    setColour(ComboBox::outlineColourId, Colour(0xff50555e));
    setColour(TextButton::buttonColourId, panel.brighter(.12f));
    setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour(Label::textColourId, ink);
  }
  void drawRotarySlider(Graphics &g, int x, int y, int w, int h, float value,
                        float start, float end, Slider &s) override {
    auto center = Point<float>(x + w * .5f, y + h * .5f);
    float radius = std::min(w, h) * .43f;
    float angle = start + value * (end - start);
    auto accent = s.findColour(Slider::rotarySliderFillColourId);
    auto arc = [&](float until, Colour c) {
      Path p;
      p.addCentredArc(center.x, center.y, radius, radius, 0, start, until,
                      true);
      g.setColour(c);
      g.strokePath(p, PathStrokeType(3.3f, PathStrokeType::curved,
                                     PathStrokeType::rounded));
    };
    arc(end, Colour(0xff101216));
    arc(angle, accent);
    auto rect =
        Rectangle<float>(radius * 1.62f, radius * 1.62f).withCentre(center);
    g.setColour(Colour(0xff111317));
    g.fillEllipse(rect.translated(0, 3));
    g.setGradientFill(ColourGradient(Colour(0xff50555c), 0, rect.getY(),
                                     Colour(0xff202329), 0, rect.getBottom(),
                                     false));
    g.fillEllipse(rect);
    g.setColour(s.hasKeyboardFocus(true) ? accent : Colour(0xff686b70));
    g.drawEllipse(rect, 1);
    g.setColour(ink);
    g.drawLine({center.getPointOnCircumference(radius * .39f, angle),
                center.getPointOnCircumference(radius * .75f, angle)},
               2.8f);
  }
};
struct Keys final : MidiKeyboardComponent {
  Keys(MidiKeyboardState &s) : MidiKeyboardComponent(s, horizontalKeyboard) {
    setAvailableRange(36, 84);
    setScrollButtonsVisible(false);
    clearKeyMappings();
    setKeyPressBaseOctave(4);
    String codes = "awsedftgyhujk";
    for (int i = 0; i < codes.length(); ++i)
      setKeyPressForNote(KeyPress(codes[i]), i);
    setColour(whiteNoteColourId, ink);
    setColour(blackNoteColourId, Colour(0xff121417));
    setColour(keyDownOverlayColourId, gold.withAlpha(.86f));
    setColour(mouseOverKeyOverlayColourId, mint.withAlpha(.32f));
  }
  void drawWhiteNote(int n, Graphics &g, Rectangle<float> r, bool down,
                     bool over, Colour line, Colour text) override {
    MidiKeyboardComponent::drawWhiteNote(n, g, r, down, over, line, text);
    if (n >= 48 && n <= 60) {
      g.setColour(base);
      g.setFont(FontOptions(14, Font::bold));
      g.drawText(String("AWSEDFTGYHUJK").substring(n - 48, n - 47),
                 r.removeFromBottom(46).removeFromTop(20),
                 Justification::centred);
    }
  }
  void drawBlackNote(int n, Graphics &g, Rectangle<float> r, bool down,
                     bool over, Colour fill) override {
    MidiKeyboardComponent::drawBlackNote(n, g, r, down, over, fill);
    if (n >= 48 && n <= 60) {
      g.setColour(ink);
      g.setFont(FontOptions(13, Font::bold));
      g.drawText(String("AWSEDFTGYHUJK").substring(n - 48, n - 47),
                 r.removeFromBottom(25), Justification::centred);
    }
  }
};
struct Surface final : Component,
                       private MidiKeyboardState::Listener,
                       private Timer {
  Skin skin;
  Preview host;
  AudioDeviceManager devices;
  MidiKeyboardState state;
  Keys keys{state};
  ComboBox presets, wave, voices, input;
  TextButton save{"Save copy"}, panic{"All notes off"};
  std::array<Slider, 8> knobs;
  const std::array<int, 8> cc{74, 71, 16, 73, 72, 1, 91, 21};
  const std::array<String, 8> names{"Cutoff", "Resonance", "Spacing",
                                    "Attack", "Release",   "Mod wheel",
                                    "Delay",  "Feedback"};
  Array<MidiDeviceInfo> ports;
  std::unique_ptr<MidiInput> external;
  File folder = File::getSpecialLocation(File::userApplicationDataDirectory)
                    .getChildFile("Bentriarch/Presets");
  Array<File> files;
  String status;
  float meter = 0;
  bool online = false;
  void send(const MidiMessage &msg) {
    host.midi.handleIncomingMidiMessage(nullptr, msg);
  }
  void control(int id, int v) { send(MidiMessage::controllerEvent(1, id, v)); }
  void handleNoteOn(MidiKeyboardState *, int, int n, float v) override {
    send(MidiMessage::noteOn(1, n, v));
  }
  void handleNoteOff(MidiKeyboardState *, int, int n, float) override {
    send(MidiMessage::noteOff(1, n));
  }
  void silence() {
    state.allNotesOff(1);
    control(123, 0);
  }
  void timerCallback() override {
    meter = std::max(meter * .84f, float(host.peak.load()) * .0001f);
    repaint(777, 0, 227, 72);
  }
  void focusKeys() {
    if (isShowing())
      keys.grabKeyboardFocus();
  }
  void stop() {
    if (external)
      external->stop();
    silence();
    devices.removeAudioCallback(&host);
    if (host.synth)
      host.midi.drain(*host.synth);
  }
  void start() {
    devices.addAudioCallback(&host);
    if (external)
      external->start();
    focusKeys();
    repaint();
  }
  void display(const Engine &e) {
    wave.setSelectedId(e.wave + 1, dontSendNotification);
    voices.setSelectedId(e.voiceLimit(), dontSendNotification);
    auto time = [](float sec) {
      return 127 * std::log(sec / .002f) / std::log(5000.f);
    };
    float val[] = {127 * std::log2(e.cutoff / 40) / 8.5f,
                   127 * e.res,
                   64 + e.spacing * (e.spacing < 0 ? 64 : 63) / 3,
                   time(e.amp.attack),
                   time(e.amp.release),
                   0,
                   127 * e.delay,
                   127 * e.feedback / .92f};
    for (int i = 0; i < 8; i++)
      knobs[i].setValue(val[i], dontSendNotification);
  }
  void load() {
    int id = presets.getSelectedId();
    if (!online || id <= 0)
      return;
    auto e = std::make_unique<Engine>(48000, id == 2 ? .155f : .25f);
    e->candidate = 1;
    e->factor = 4;
    e->amp.curved = e->contour.curved = true;
    if (id == 2) {
      e->wave = 4;
      e->matrix.set(1, 7, .75f);
      e->matrix.set(1, 6, -.27f);
      e->matrix.set(0, 4, .48f);
      e->matrix.set(2, 6, .5f);
      e->matrix.set(3, 10, .34f);
      e->matrix.set(0, 0, .065f);
      e->matrix.set(0, 2, -.065f);
      e->matrix.set(3, 5, .24f);
      e->matrix.set(4, 11, .25f);
    }
    if (id >= 3) {
      std::ifstream stream(files[id - 3].getFullPathName().toStdString());
      e = readPreset(stream, 48000);
      if (!e) {
        status = "Unreadable preset";
        repaint();
        return;
      }
    }
    stop();
    host.preset = presetText(*e);
    display(*e);
    status = "";
    start();
  }
  void saveCopy() {
    if (!online)
      return;
    stop();
    auto file = folder.getNonexistentChildFile(
        "Take " + Time::getCurrentTime().formatted("%H%M%S"), ".bent", false);
    if (host.synth && folder.createDirectory().wasOk() &&
        saveNewPreset(file.getFullPathName().toRawUTF8(), *host.synth)) {
      host.preset = presetText(*host.synth);
      display(*host.synth);
      files.add(file);
      presets.addItem(file.getFileNameWithoutExtension(), files.size() + 2);
      presets.setSelectedId(files.size() + 2, dontSendNotification);
      status = "Saved";
    } else
      status = "Save failed";
    start();
  }
  Surface() {
    setLookAndFeel(&skin);
    host.live = true;
    state.addListener(this);
    for (auto *c : {&presets, &wave, &voices, &input})
      addAndMakeVisible(*c);
    addAndMakeVisible(keys);
    addAndMakeVisible(save);
    addAndMakeVisible(panic);
    presets.addItem("Initial saw", 1);
    presets.addItem("Tidal", 2);
    files = folder.findChildFiles(File::findFiles, false, "*.bent");
    for (int i = 0; i < files.size(); ++i)
      presets.addItem(files[i].getFileNameWithoutExtension(), i + 3);
    presets.setSelectedId(1, dontSendNotification);
    presets.onChange = [this] { load(); };
    save.onClick = [this] { saveCopy(); };
    panic.onClick = [this] {
      silence();
      focusKeys();
    };
    wave.addItemList({"Saw", "Square", "Triangle", "Sine", "Pulse"}, 1);
    voices.addItem("Mono", 1);
    voices.addItem("Duo", 2);
    voices.addItem("Four notes", 4);
    wave.onChange = [this] {
      control(81, 25 * (wave.getSelectedId() - 1) + 10);
      focusKeys();
    };
    voices.onChange = [this] {
      control(80, voices.getSelectedId() == 1   ? 0
                  : voices.getSelectedId() == 2 ? 64
                                                : 127);
      focusKeys();
    };
    ports = MidiInput::getAvailableDevices();
    input.addItem("Mac keyboard", 1);
    for (int i = 0; i < ports.size(); ++i)
      input.addItem(ports[i].name, i + 2);
    input.setSelectedId(1, dontSendNotification);
    input.onChange = [this] {
      if (external)
        external->stop();
      external.reset();
      silence();
      int n = input.getSelectedId() - 2;
      if (n >= 0) {
        external = MidiInput::openDevice(ports[n].identifier, &host.midi);
        if (external)
          external->start();
        else {
          status = "MIDI unavailable";
          input.setSelectedId(1, dontSendNotification);
        }
      }
      focusKeys();
      repaint();
    };
    for (int i = 0; i < 8; ++i) {
      auto &k = knobs[i];
      addAndMakeVisible(k);
      k.setName(names[i]);
      k.setTitle(names[i]);
      k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
      k.setRange(0, 127, 0);
      k.setTextBoxStyle(Slider::TextBoxBelow, true, 100, 21);
      k.setColour(Slider::rotarySliderFillColourId, i < 3    ? mint
                                                    : i < 5  ? gold
                                                    : i == 5 ? violet
                                                             : coral);
      k.textFromValueFunction = [i](double v) -> String {
        if (i == 0)
          return String(int(std::round(40 * std::exp2(v * 8.5 / 127)))) + " Hz";
        if (i == 2)
          return String((v - 64) * 3 / (v < 64 ? 64 : 63), 2) + " oct";
        if (i == 3 || i == 4)
          return String(int(std::round(2 * std::pow(5000, v / 127)))) + " ms";
        return String(int(std::round(v * (i == 7 ? 92 : 100) / 127))) + "%";
      };
      k.updateText();
      k.onValueChange = [this, i] {
        control(cc[i], int(std::round(knobs[i].getValue())));
      };
      k.onDragEnd = [this] { focusKeys(); };
    }
    for (auto *c : {&presets, &wave, &voices, &input})
      c->setWantsKeyboardFocus(true);
    presets.setTitle("Preset");
    wave.setTitle("Waveform");
    voices.setTitle("Voice mode");
    input.setTitle("MIDI input");
    setSize(1000, 494);
    status = devices.initialiseWithDefaultDevices(0, 2);
    online = status.isEmpty();
    if (online)
      load();
    startTimerHz(30);
  }
  ~Surface() override {
    stopTimer();
    state.removeListener(this);
    if (online)
      stop();
    setLookAndFeel(nullptr);
  }
  void resized() override {
    presets.setBounds(252, 19, 186, 34);
    save.setBounds(446, 19, 104, 34);
    input.setBounds(575, 19, 178, 34);
    wave.setBounds(25, 89, 178, 34);
    voices.setBounds(215, 89, 150, 34);
    panic.setBounds(843, 89, 132, 34);
    for (int i = 0; i < 8; i++)
      knobs[i].setBounds(22 + 120 * i, 172, 116, 109);
    keys.setBounds(20, 316, 960, 158);
    keys.setKeyWidth(960.f / 29);
  }
  void paint(Graphics &g) override {
    g.fillAll(base);
    g.setColour(panel);
    g.fillRoundedRectangle(12, 72, 976, 220, 9);
    g.setColour(gold);
    g.fillRoundedRectangle(23, 21, 5, 31, 2);
    g.setFont(FontOptions(29, Font::bold));
    g.setColour(ink);
    g.drawText("Bentriarch", 40, 12, 205, 48, Justification::centredLeft);
    g.setFont(FontOptions(14));
    g.setColour(ink.withAlpha(.85f));
    g.drawText(status.isEmpty()
                   ? "White keys: A S D F G H J K     Sharps: W E T Y U"
                   : status,
               383, 87, 448, 36, Justification::centredLeft);
    g.drawText("Out", 774, 17, 38, 38, Justification::centredLeft);
    float level =
        juce::jlimit(0.f, 1.f, 1 + Decibels::gainToDecibels(meter, -60.f) / 60);
    for (int i = 0; i < 24; i++) {
      g.setColour(i < level * 24 ? (i > 20 ? coral : mint) : panel);
      g.fillRect(810 + i * 7, 28, 5, 16);
    }
    for (int i = 0; i < 8; ++i) {
      g.setColour(knobs[i].findColour(Slider::rotarySliderFillColourId));
      g.setFont(FontOptions(15, Font::bold));
      g.drawText(names[i], 22 + i * 120, 144, 116, 24, Justification::centred);
    }
    if (keys.hasKeyboardFocus(true)) {
      g.setColour(gold);
      g.drawRect(keys.getBounds().expanded(2), 1);
    }
  }
};
struct App final : JUCEApplication {
  struct Window final : DocumentWindow {
    Window()
        : DocumentWindow("Bentriarch", base,
                         DocumentWindow::closeButton |
                             DocumentWindow::minimiseButton) {
      setUsingNativeTitleBar(true);
      setContentOwned(new Surface, true);
      centreWithSize(getWidth(), getHeight());
      setVisible(true);
      getContentComponent()->grabKeyboardFocus();
    }
    void closeButtonPressed() override {
      JUCEApplication::getInstance()->systemRequestedQuit();
    }
  };
  std::unique_ptr<Window> window;
  const String getApplicationName() override { return "Bentriarch"; }
  const String getApplicationVersion() override { return "0.10.0"; }
  void initialise(const String &args) override {
    if (args == "--self-test") {
      Surface test;
      test.presets.setSelectedId(2, dontSendNotification);
      test.load();
      test.state.noteOn(1, 48, .8f);
      Thread::sleep(350);
      test.state.noteOff(1, 48, 0);
      Thread::sleep(500);
      test.stop();
      bool ok = test.online && test.host.active > 1000 &&
                test.host.quietFrames > 1000 && test.host.synth &&
                test.host.synth->wave == 4 && test.host.midi.drops == 0;
      std::cout << "JUCE keyboard state to device: " << test.host.active.load()
                << " non-silent frames, " << test.host.quietFrames.load()
                << " trailing silent frames, " << test.host.midi.drops.load()
                << " drops" << std::endl;
      test.online = false;
      setApplicationReturnValue(ok ? 0 : 1);
      quit();
      return;
    }
    window = std::make_unique<Window>();
    static_cast<Surface *>(window->getContentComponent())->focusKeys();
  }
  void shutdown() override { window.reset(); }
};
} // namespace
START_JUCE_APPLICATION(App)
