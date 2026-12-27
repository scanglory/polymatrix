#pragma once
// Moving parts of the front panel. Everything here is measured in panel units:
// the printed panel drawing's own scale, shown at whatever size the window is.
// Included in the instrument namespace, after Controls.h.
namespace Panel {
constexpr int width = 3860, height = 1690;
// Drawing coordinates to panel units.
constexpr float dx = 52, dy = -34;
inline Point<float> at(float x, float y) { return {x + dx, y + dy}; }

// Shared by every control: a plain-English hint, a right-click menu and a
// report to the panel whenever the hand is on it.
struct Control : PanelDial {
  String label;                          // As printed.
  std::function<String()> hint;          // What it does, for the hint bar.
  std::function<void(PopupMenu &)> menu; // Extra right-click entries.
  std::function<void(Control &, bool)> moved;
  std::function<void(Control &)> asked; // Right-clicked.
  bool numeric = true;
  Control() {
    setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle(Slider::NoTextBox, true, 0, 0);
    setPopupMenuEnabled(false);
    setMouseDragSensitivity(560);
    // Shift is the fine-adjust key.
    setVelocityModeParameters(.35, 1, 0, true, ModifierKeys::shiftModifier);
  }
  float part() { return float(valueToProportionOfLength(getValue())); }
  bool menuClick = false;
  void mouseDown(const MouseEvent &e) override {
    menuClick = e.mods.isPopupMenu();
    if (menuClick) {
      if (asked) asked(*this);
      return;
    }
    press(e);
  }
  virtual void press(const MouseEvent &e) { PanelDial::mouseDown(e); }
  void mouseDrag(const MouseEvent &e) override {
    if (!menuClick) PanelDial::mouseDrag(e);
  }
  void mouseUp(const MouseEvent &e) override {
    if (!menuClick) PanelDial::mouseUp(e);
  }
  void mouseWheelMove(const MouseEvent &e, const MouseWheelDetails &d) override {
    PanelDial::mouseWheelMove(e, d);
    if (moved) moved(*this, false);
  }
  void startedDragging() override { if (moved) moved(*this, true); }
  void stoppedDragging() override { if (moved) moved(*this, false); }
  void valueChanged() override {
    if (moved && (isMouseButtonDown() || hasKeyboardFocus(true))) moved(*this, isMouseButtonDown());
  }
  void focusRing(Graphics &g, Point<float> c, float r) {
    if (hasKeyboardFocus(true)) ring(g, c, r, Colour(0xffffb03a), 4);
  }
};

struct Knob final : Control {
  float diameter;
  explicit Knob(float d) : diameter(d) {
    const int side = roundToInt(d * 1.42f);
    setSize(side, side);
  }
  bool hitTest(int x, int y) override {
    return getLocalBounds().toFloat().getCentre().getDistanceFrom({float(x), float(y)}) < diameter * .68f;
  }
  void paint(Graphics &g) override {
    const auto c = getLocalBounds().toFloat().getCentre();
    const float size = diameter * 96.f / 86.f;
    sprite(g, art().knob, jlimit(0, 99, roundToInt(part() * 99)), 10, 168, 168, c, size, size);
    // The painted dot, kept readable at any window size.
    const auto dot = c.getPointOnCircumference(diameter * .368f, degreesToRadians(-150 + 300 * part()));
    g.setColour(Colours::white);
    g.fillEllipse(Rectangle<float>(11, 11).withCentre(dot));
    if (!isEnabled()) {
      g.setColour(Colours::black.withAlpha(.35f));
      g.fillEllipse(Rectangle<float>(diameter, diameter).withCentre(c));
    }
    focusRing(g, c, diameter * .55f);
  }
};

// A pointer switch. Stops sit 30 degrees apart, and clicking a printed
// legend turns straight to it.
struct Selector final : Control {
  int first;
  std::vector<int> choices; // Host choice behind each stop.
  std::unique_ptr<ParameterAttachment> link;
  std::function<int(int)> resolve; // For a choice that has no stop of its own.
  std::function<void(int)> chosen;
  Selector(int firstFrame, std::vector<int> c) : first(firstFrame), choices(std::move(c)) {
    setRange(0, double(choices.size() - 1), 1);
    setMouseDragSensitivity(90 * int(choices.size()));
    detents = int(choices.size());
    numeric = false;
    setSize(200, 200);
  }
  void attach(RangedAudioParameter &p) {
    setName(p.paramID);
    link = std::make_unique<ParameterAttachment>(p, [this](float v) { show(roundToInt(v)); });
    onValueChange = [this] { link->setValueAsCompleteGesture(float(choices[size_t(getValue())])); };
    link->sendInitialUpdate();
    if (auto it = std::find(choices.begin(), choices.end(), roundToInt(p.convertFrom0to1(p.getDefaultValue())));
        it != choices.end())
      setDoubleClickReturnValue(true, double(it - choices.begin()));
  }
  void show(int choice) {
    if (resolve) choice = resolve(choice);
    auto it = std::find(choices.begin(), choices.end(), choice);
    if (it != choices.end()) setValue(double(it - choices.begin()), dontSendNotification);
  }
  float angle(int stop) const { return -75.f + 30.f * float(first + stop); }
  bool hitTest(int x, int y) override { return Point<float>(100, 100).getDistanceFrom({float(x), float(y)}) < 82; }
  void press(const MouseEvent &e) override {
    const auto d = e.position - Point<float>(100, 100);
    if (d.getDistanceFromOrigin() > 46) {
      const float a = radiansToDegrees(std::atan2(d.x, -d.y));
      for (int i = 0; i < int(choices.size()); ++i)
        if (std::abs(a - angle(i)) < 15) {
          setValue(i, sendNotificationSync);
          if (moved) moved(*this, false);
          menuClick = true; // The click is complete.
          return;
        }
    }
    Control::press(e);
  }
  void paint(Graphics &g) override {
    sprite(g, art().selector, first + int(getValue()), 7, 320, 320, {100, 100}, 200, 200);
    focusRing(g, {100, 100}, 48);
  }
};

// A three-way toggle. Clicking a word below it flips it there.
struct Toggle final : Control {
  std::array<int, 3> choices{0, 1, 2};
  std::unique_ptr<ParameterAttachment> link;
  int spread;
  explicit Toggle(int gap) : spread(gap) {
    setRange(0, 2, 1);
    setMouseDragSensitivity(200);
    detents = 3;
    numeric = false;
    setSize(gap * 3, 128);
  }
  void attach(RangedAudioParameter &p, std::array<int, 3> c) {
    setName(p.paramID);
    choices = c;
    link = std::make_unique<ParameterAttachment>(p, [this](float v) {
      for (int i = 0; i < 3; ++i)
        if (choices[i] == roundToInt(v)) setValue(i, dontSendNotification);
    });
    onValueChange = [this] { link->setValueAsCompleteGesture(float(choices[size_t(getValue())])); };
    link->sendInitialUpdate();
  }
  void press(const MouseEvent &e) override {
    menuClick = true;
    const float x = e.position.x - getWidth() * .5f;
    int next = jlimit(0, 2, 1 + roundToInt(x / float(spread)));
    // On the lever itself, each side nudges one step.
    if (e.position.y < 78 && std::abs(x) < 34)
      next = jlimit(0, 2, int(getValue()) + (x < 0 ? -1 : 1));
    setValue(next, sendNotificationSync);
    if (moved) moved(*this, false);
  }
  void mouseUp(const MouseEvent &) override {}
  void paint(Graphics &g) override {
    const Point<float> c(getWidth() * .5f, 55);
    sprite(g, art().toggle, int(getValue()), 3, 224, 224, c, 110, 110);
    focusRing(g, c, 34);
  }
};

struct Fader final : Control {
  static constexpr float travel = 291, margin = 54;
  Fader() {
    setSliderStyle(Slider::LinearVertical);
    setSliderSnapsToMousePosition(false);
    setMouseDragSensitivity(int(travel));
    setSize(170, int(travel + 2 * margin));
  }
  float y() { return margin + travel * (1 - part()); }
  bool hitTest(int x, int) override { return x > 12 && x < 158; }
  void press(const MouseEvent &e) override {
    // A click on the scale brings the cap there. A grab on the cap never jumps.
    if (std::abs(e.position.y - y()) > 26)
      setValue(proportionOfLengthToValue(jlimit(0.f, 1.f, 1 - (e.position.y - margin) / travel)), sendNotificationSync);
    Control::press(e);
  }
  void paint(Graphics &g) override {
    g.setOpacity(1);
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(art().slider, Rectangle<float>(170, 100).withCentre({85, y()}));
    if (hasKeyboardFocus(true)) {
      g.setColour(Colour(0xffffb03a));
      g.drawRoundedRectangle(Rectangle<float>(126, 48).withCentre({85, y()}), 6, 4);
    }
  }
};

struct Wheel final : Control {
  Wheel() {
    setSliderStyle(Slider::LinearVertical);
    setSliderSnapsToMousePosition(false);
    setMouseDragSensitivity(270);
    setScrollWheelEnabled(false);
    setSize(68, 318);
  }
  void paint(Graphics &g) override {
    g.setColour(Colours::black);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 12);
    sprite(g, art().wheel, jlimit(0, 40, roundToInt(part() * 40)), 41, 84, 393,
           getLocalBounds().toFloat().getCentre(), 64, 300);
    if (hasKeyboardFocus(true)) {
      g.setColour(Colour(0xffffb03a));
      g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 12, 4);
    }
  }
};

// Translucent push button with a lamp inside.
struct Lamp final : TextButton {
  enum Tint { red, yellow, green, blue };
  Tint tint;
  bool lit = false;
  std::function<String()> hint;
  std::function<void()> asked;
  Lamp(String name, Tint t) : TextButton(name), tint(t) { setSize(84, 84); }
  void light(bool on) {
    if (on != lit) { lit = on; repaint(); }
  }
  bool hitTest(int x, int y) override { return getLocalBounds().reduced(4).contains(x, y); }
  void mouseDown(const MouseEvent &e) override {
    if (e.mods.isPopupMenu()) { if (asked) asked(); return; }
    TextButton::mouseDown(e);
  }
  void paintButton(Graphics &g, bool hover, bool down) override {
    const auto c = getLocalBounds().toFloat().getCentre().translated(0, down ? 1.5f : 0.f);
    const bool on = lit || (getClickingTogglesState() && getToggleState());
    if (on) {
      static const Colour lamps[]{Colour(0xffff4a2a), Colour(0xfffff27a), Colour(0xff8dff4f), Colour(0xff7fe4ff)};
      glow(g, c, 42, lamps[tint].withAlpha(.55f));
    }
    const float size = down ? 77.f : 80.f;
    sprite(g, art().button, tint * 2 + (on ? 1 : 0), 8, 160, 160, c, size, size);
    if (hover && !down) {
      g.setColour(Colours::white.withAlpha(.10f));
      g.fillRoundedRectangle(Rectangle<float>(70, 70).withCentre(c), 10);
    }
    if (hasKeyboardFocus(true)) {
      g.setColour(Colour(0xffffb03a));
      g.drawRoundedRectangle(Rectangle<float>(80, 80).withCentre(c), 12, 4);
    }
  }
};

struct Led final : Component {
  Colour colour{0xffff2a18};
  bool on = false;
  Led() {
    setInterceptsMouseClicks(false, false);
    setSize(64, 64);
  }
  void set(bool lit, Colour c = Colour(0xffff2a18)) {
    if (lit == on && c == colour) return;
    on = lit;
    colour = c;
    repaint();
  }
  void paint(Graphics &g) override { drawLed(g, {32, 32}, colour, on); }
};
// The small sync switches between oscillators light when they are on.
struct SyncLamp final : TextButton {
  std::function<String()> hint;
  explicit SyncLamp(String name) : TextButton(name) { setSize(100, 64); }
  void paintButton(Graphics &g, bool hover, bool) override {
    const Point<float> c(66, 32);
    if (hover) glow(g, c, 30, Colours::white.withAlpha(.5f));
    drawLed(g, c, Colour(0xffff3a20), getToggleState(), 12.5f);
    if (hasKeyboardFocus(true)) ring(g, c, 24, Colour(0xffffb03a), 4);
  }
};
} // namespace Panel
