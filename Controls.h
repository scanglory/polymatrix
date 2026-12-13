#pragma once
#include <InstrumentArt.h>
#include <juce_audio_utils/juce_audio_utils.h>
namespace {
using namespace juce;
const Colour base(0xff171a1f), panel(0xff242830), ink(0xfff0eee8),
    gold(0xffd9a441), mint(0xff6ca89a), violet(0xffa58bc8), coral(0xffd47c67);
inline void faceplate(Graphics &g, Rectangle<float> r) {
  g.setGradientFill(ColourGradient(Colour(0xff343a42), 0, r.getY(),
                                   Colour(0xff1b1f25), 0, r.getBottom(),
                                   false));
  g.fillRoundedRectangle(r, 9);
  g.setColour(Colours::white.withAlpha(.18f));
  g.drawRoundedRectangle(r.reduced(.5f), 9, 1);
}
const Colour printInk(0xff111416), skyPlate(0xff94d3e5), leafPlate(0xff88cb79),
    sunPlate(0xffede579), redPlate(0xfff08269);
inline void modulePlate(Graphics &g, Rectangle<float> r, Colour finish) {
  g.setGradientFill(ColourGradient(finish.brighter(.06f), r.getX(), r.getY(),
                                   finish.darker(.14f), r.getRight(), r.getBottom(), false));
  g.fillRoundedRectangle(r, 4);
  // Tile a small Cycles sample under the legends. Preserve the colour coding.
  static const Image enamel=ImageCache::getFromMemory(InstrumentArt::Finish_png,
                                                       InstrumentArt::Finish_pngSize);
  g.setTiledImageFill(enamel,0,0,finish==printInk ? .36f : .075f);
  g.fillRoundedRectangle(r.reduced(1),3);
  g.setColour(Colours::black.withAlpha(.46f));
  g.drawHorizontalLine(roundToInt(r.getBottom()-2),r.getX()+4,r.getRight()-4);
  g.setColour(Colours::white.withAlpha(.12f));
  g.drawHorizontalLine(roundToInt(r.getY()+1),r.getX()+4,r.getRight()-4);
  g.setColour(Colours::white.withAlpha(.35f));
  g.drawRoundedRectangle(r.reduced(.65f), 4, 1.3f);
}
struct PanelDial final : Slider {
  bool lightPlate = false;
  void onLightPlate(bool light) {
    lightPlate = light;
    setColour(textBoxTextColourId, light ? printInk : ink);
  }
  PanelDial() {
    setWantsKeyboardFocus(true);
    setMouseClickGrabsKeyboardFocus(false);
  }
  void focusGained(FocusChangeType cause) override {
    Slider::focusGained(cause);
    repaint();
  }
  void focusLost(FocusChangeType cause) override {
    Slider::focusLost(cause);
    repaint();
  }
};
struct PlateSwitch final : TextButton {
  PlateSwitch() : TextButton("Panel colours") {
    setTitle("Colour-coded panels");
    setTooltip("Switch between graphite and colour-coded panels");
    setClickingTogglesState(true);
  }
  void paintButton(Graphics &g, bool hover, bool down) override {
    auto r = getLocalBounds().toFloat().reduced(1);
    g.setColour(hover || down ? panel.brighter(.22f) : printInk);
    g.fillRoundedRectangle(r, 5);
    g.setColour(hasKeyboardFocus(true) ? ink : Colour(0xff64686c));
    g.drawRoundedRectangle(r, 5, 1);
    const Colour swatches[]{skyPlate, leafPlate, redPlate};
    for (int i = 0; i < 3; ++i) {
      g.setColour(getToggleState() ? ink.withAlpha(.42f + .26f*i) : swatches[i]);
      g.fillRoundedRectangle(7.f + i * 7, 8, 5, 18, 1);
    }
  }
};
struct Skin final : LookAndFeel_V4 {
  bool graphite = false;
  const Image dial = ImageCache::getFromMemory(InstrumentArt::Dial_png,
                                                InstrumentArt::Dial_pngSize);
  Skin() {
    setColour(ComboBox::backgroundColourId, base);
    setColour(ComboBox::outlineColourId, Colour(0xff50555e));
    setColour(TextButton::buttonColourId, panel.brighter(.12f));
    setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour(Label::textColourId, ink);
  }
  void drawComboBox(Graphics &g, int w, int h, bool pressed, int, int, int, int,
                    ComboBox &c) override {
    auto box = Rectangle<float>(.5f, .5f, w - 1.f, h - 1.f);
    g.setColour(Colour(0xff101317));
    g.fillRoundedRectangle(box, 5);
    g.setColour(pressed || c.hasKeyboardFocus(true) ? gold
                                                    : Colour(0xff464b52));
    g.drawRoundedRectangle(box, 5, 1);
    g.setColour(gold);
    Path caret;
    caret.startNewSubPath(w - 20, h * .5f - 2);
    caret.lineTo(w - 15, h * .5f + 3);
    caret.lineTo(w - 10, h * .5f - 2);
    g.strokePath(caret, PathStrokeType(1.6f));
  }
  void positionComboBoxText(ComboBox &c, Label &l) override {
    if (c.getWidth() < 100) {
      l.setBounds(1, 0, c.getWidth()-19, c.getHeight());
      l.setFont(FontOptions(12, Font::bold));
      return;
    }
    l.setBounds(8, 0, c.getWidth() - 34, c.getHeight());
    l.setFont(FontOptions(15, Font::bold));
  }
  void drawButtonBackground(Graphics &g, Button &b, const Colour &, bool hover,
                            bool down) override {
    bool active = b.getToggleState();
    auto box = b.getLocalBounds().toFloat().reduced(.7f);
    g.setColour(active  ? (graphite ? Colour(0xffb62923) : gold)
                : down  ? base
                : hover ? Colour(0xff404752)
                        : Colour(0xff31363f));
    g.fillRoundedRectangle(box, 5);
    g.setColour(b.hasKeyboardFocus(true) ? ink
                : active                 ? (graphite ? Colour(0xffff7360) : gold)
                                         : Colour(0xff535a64));
    g.drawRoundedRectangle(box, 5, 1);
  }
  void drawButtonText(Graphics &g, TextButton &b, bool, bool) override {
    g.setColour((b.getToggleState() && !graphite ? base : ink)
                    .withAlpha(b.isEnabled() ? 1.f : .44f));
    g.setFont(FontOptions(14, Font::bold));
    g.drawText(b.getButtonText(), b.getLocalBounds(), Justification::centred);
  }
  void drawToggleButton(Graphics &g, ToggleButton &b, bool hover,
                        bool down) override {
    bool on = b.getToggleState();
    g.setColour(on ? coral : hover ? ink : Colour(0xff535a64));
    g.fillRoundedRectangle(3, 10, 28, 14, 7);
    g.setColour(base);
    g.fillEllipse(on ? 18 : 5, 12, 10, 10);
    g.setColour(on ? coral : ink);
    g.setFont(FontOptions(14, Font::bold));
    g.drawText(b.getButtonText(), 37, 0, b.getWidth() - 37, b.getHeight(),
               Justification::centredLeft);
    if (b.hasKeyboardFocus(true)) {
      g.setColour(ink);
      g.drawRect(b.getLocalBounds());
    }
  }
  void drawLinearSlider(Graphics &g, int x, int y, int w, int h, float pos,
                        float, float, Slider::SliderStyle, Slider &s) override {
    auto mid = x + w * .5f, cy = y + h * .5f;
    if (s.isVertical()) {
      g.setColour(ink.withAlpha(.55f));
      for (int n=0; n<=20; ++n) {
        float span = n%5 ? w*.27f : w*.4f;
        g.drawHorizontalLine(y+h*n/20,mid-span,mid+span);
      }
      g.setColour(Colours::black);
      g.fillRoundedRectangle(mid-4,y-3,8,h+6,3);
      ColourGradient handle(Colour(0xff575b60),mid,pos-9,Colours::black,mid,pos+9,false);
      handle.addColour(.45,Colour(0xff16171a));
      g.setGradientFill(handle);
      g.fillRoundedRectangle(x+2,pos-9,w-4,18,3);
      g.setColour(ink);
      g.fillRect(float(x+3),pos-1,float(w-6),2.f);
      if (s.hasKeyboardFocus(true)) g.drawRect(s.getLocalBounds());
      return;
    }
    g.setColour(base);
    g.fillRoundedRectangle(float(x), cy - 3, float(w), 6, 3);
    g.setColour(s.findColour(Slider::trackColourId));
    g.fillRect(std::min(pos, mid), cy - 2, std::abs(mid - pos), 4.f);
    g.setColour(ink);
    g.drawVerticalLine(int(mid), cy - 8, cy + 8);
    g.fillRoundedRectangle(pos - 5, cy - 9, 10, 18, 2);
    if (s.hasKeyboardFocus(true))
      g.drawRect(s.getLocalBounds());
  }
  void drawRotarySlider(Graphics &g, int x, int y, int w, int h, float value,
                        float start, float end, Slider &s) override {
    auto center = Point<float>(x + w * .5f, y + h * .5f);
    float radius = std::min(w, h) * .48f;
    float angle = start + value * (end - start);
    auto accent = s.findColour(Slider::rotarySliderFillColourId);
    auto point = [&](float r, float a) {
      return center.getPointOnCircumference(radius * r, a);
    };
    auto ring = [&](float r) {
      return Rectangle<float>(radius * r * 2, radius * r * 2)
          .withCentre(center);
    };
    auto *dialControl = dynamic_cast<PanelDial*>(&s);
    const bool light = dialControl && dialControl->lightPlate;
    const bool compact = radius < 26;
    const int divisions = compact ? 12 : 30;
    for (int i = 0; i <= divisions; i++) {
      float a = start + (end - start) * i / divisions;
      bool major = i % (divisions / 6) == 0;
      g.setColour(light ? printInk.withAlpha(major || a <= angle ? 1.f : .60f)
                        : a <= angle ? accent.brighter(.18f) : Colour(0xff929598));
      g.drawLine({point(major ? .85f : .93f, a), point(1.f, a)},
                 major ? (compact ? 1.35f : 2.f) : 1.f);
    }
    for (int i = 3; i > 0; --i) {
      g.setColour(Colours::black.withAlpha(.22f));
      g.fillEllipse(ring(.78f + i * .012f).translated(.5f, radius * i * .034f));
    }
    // The reflected light stays fixed while the painted index tracks the
    // host's continuous angle, including fine drag and automation.
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.setOpacity(1.f);
    g.drawImage(dial, ring(.805f));
    const float width = std::clamp(radius * .087f, 2.f, 4.f);
    const Line<float> index(point(compact ? .32f : .43f, angle),
                            point(.765f, angle));
    g.setColour(Colour(0xff151313));
    g.drawLine(index, width + 1.3f);
    g.setColour(light || s.hasKeyboardFocus(true) ? ink : accent.brighter(.48f));
    g.drawLine(index, width);
    if (s.hasKeyboardFocus(true)) {
      g.setColour(light ? printInk : ink);
      g.drawEllipse(ring(.84f), 2.f);
    }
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
    g.setColour(Colour(0xff131519));
    g.fillRect(r);
    auto key = r.reduced(.6f, 0);
    g.setColour(down ? gold.darker() : Colour(0xffafa99d));
    g.fillRoundedRectangle(key, 3);
    g.setGradientFill(ColourGradient(down ? gold : Colour(0xffc7c4bd), 0,
                                     r.getY(),
                                     down   ? gold
                                     : over ? Colour(0xffd1e6e1)
                                            : ink,
                                     0, r.getY() + 24, false));
    g.fillRoundedRectangle(key.withTrimmedBottom(down ? 1.f : 5.f), 2);
    if (n % 12 == 0) {
      g.setFont(FontOptions(11));
      g.setColour(base.withAlpha(.72f));
      g.drawText("C" + String(n / 12 - 1), r.withTop(r.getBottom() - 24),
                 Justification::centred);
    }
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
    g.setColour(Colours::black.withAlpha(.25f));
    g.fillRoundedRectangle(r.translated(1, 3), 2);
    g.setColour(Colour(0xff0a0c0e));
    g.fillRoundedRectangle(r, 2);
    auto cap = r.reduced(2, 0).withTrimmedBottom(6);
    g.setGradientFill(ColourGradient(down ? gold : Colour(0xff121417), 0,
                                     r.getY(),
                                     down   ? gold.darker(.28f)
                                     : over ? Colour(0xff545a62)
                                            : Colour(0xff30353b),
                                     0, r.getBottom(), false));
    g.fillRoundedRectangle(cap, 2);
    g.setColour(Colour(0xff65686a));
    g.drawHorizontalLine(int(cap.getBottom()) - 1, cap.getX() + 1,
                         cap.getRight() - 1);
    if (n >= 48 && n <= 60) {
      g.setColour(ink);
      g.setFont(FontOptions(13, Font::bold));
      g.drawText(String("AWSEDFTGYHUJK").substring(n - 48, n - 47),
                 r.removeFromBottom(25), Justification::centred);
    }
  }
};
} // namespace
