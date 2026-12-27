#pragma once
#include <InstrumentArt.h>
#include <bitset>
#include <juce_audio_utils/juce_audio_utils.h>
namespace {
using namespace juce;
// The instrument's own colours, artwork and lettering, shared by the front
// panel and every settings page.
namespace Panel {
const Colour black(0xff1b1b1d), white(0xffeceae6), blue(0xff6cb4cf),
    yellow(0xffd3d62b), green(0xff76c546), purple(0xffa286d2);

struct Art {
  static Image load(const void *data, int size) { return ImageCache::getFromMemory(data, size); }
  const Image knob = load(InstrumentArt::Knob_png, InstrumentArt::Knob_pngSize),
              knobShadow = load(InstrumentArt::KnobShadow_png, InstrumentArt::KnobShadow_pngSize),
              selector = load(InstrumentArt::Selector_png, InstrumentArt::Selector_pngSize),
              jack = load(InstrumentArt::Jack_png, InstrumentArt::Jack_pngSize),
              toggle = load(InstrumentArt::Toggle_png, InstrumentArt::Toggle_pngSize),
              button = load(InstrumentArt::Button_png, InstrumentArt::Button_pngSize),
              slider = load(InstrumentArt::SliderCap_png, InstrumentArt::SliderCap_pngSize),
              plug = load(InstrumentArt::Plug_png, InstrumentArt::Plug_pngSize),
              wheel = load(InstrumentArt::PitchWheel_png, InstrumentArt::PitchWheel_pngSize),
              grain = load(InstrumentArt::Grain_png, InstrumentArt::Grain_pngSize);
  const Typeface::Ptr barlow = Typeface::createSystemTypefaceFor(InstrumentArt::Barlow_ttf,
                                                                 InstrumentArt::Barlow_ttfSize),
                      bebas = Typeface::createSystemTypefaceFor(InstrumentArt::BebasNeue_ttf,
                                                                InstrumentArt::BebasNeue_ttfSize),
                      michroma = Typeface::createSystemTypefaceFor(InstrumentArt::Michroma_ttf,
                                                                   InstrumentArt::Michroma_ttfSize);
};
// The panel holds one of these for as long as it is open.
using SharedArt = SharedResourcePointer<Art>;
inline const Art &art() { return *SharedArt(); }
inline Font legend(float size) {
  return Font(FontOptions(art().bebas).withHeight(size).withKerningFactor(.022f));
}
inline Font body(float size) { return Font(FontOptions(art().barlow).withHeight(size)); }
inline float textWidth(const Font &f, const String &s) { return GlyphArrangement::getStringWidth(f, s); }

// One row of a sprite sheet, drawn around a centre point.
inline void sprite(Graphics &g, const Image &sheet, int frame, int columns, int w, int h,
                   Point<float> centre, float width, float height) {
  g.setOpacity(1);
  g.setImageResamplingQuality(Graphics::highResamplingQuality);
  // A clipped image keeps the resampler from bleeding between neighbours.
  g.drawImage(sheet.getClippedImage({frame % columns * w, frame / columns * h, w, h}),
              Rectangle<float>(width, height).withCentre(centre));
}
inline void ring(Graphics &g, Point<float> c, float radius, Colour colour, float thickness) {
  g.setColour(colour);
  g.drawEllipse(Rectangle<float>(radius * 2, radius * 2).withCentre(c), thickness);
}
inline void glow(Graphics &g, Point<float> c, float radius, Colour colour) {
  g.setGradientFill(ColourGradient(colour, c, colour.withAlpha(0.f), c.translated(radius, 0), true));
  g.fillEllipse(Rectangle<float>(radius * 2, radius * 2).withCentre(c));
}

inline void drawLed(Graphics &g, Point<float> c, Colour colour, bool on, float r = 10) {
  g.setColour(Colour(0xff101012));
  g.fillEllipse(Rectangle<float>(r * 2 + 5, r * 2 + 5).withCentre(c));
  if (on) {
    glow(g, c, r * 2.4f, colour.withAlpha(.8f));
    g.setGradientFill(ColourGradient(colour.interpolatedWith(Colours::white, .75f), c, colour, c.translated(r, 0), true));
  } else
    g.setGradientFill(ColourGradient(Colour(0xffd9d6d0), c.translated(-3, -4), Colour(0xff6d6966), c.translated(r, r), true));
  g.fillEllipse(Rectangle<float>(r * 2, r * 2).withCentre(c));
}

// Powder coat over a painted area.
inline void grain(Graphics &g, Rectangle<float> r, float amount, float scale = .5f) {
  g.setFillType(FillType(art().grain, AffineTransform::scale(scale)));
  g.setOpacity(amount);
  g.fillRect(r);
}
struct Jacket {
  static void shadow(Graphics &g, const Path &p, float scale = 1) {
    g.setColour(Colours::black.withAlpha(.13f));
    for (float w : {24.f, 15.f})
      g.strokePath(p, PathStrokeType(w * scale, PathStrokeType::curved, PathStrokeType::butt),
                   AffineTransform::translation(9 * scale, 19 * scale));
  }
  static void draw(Graphics &g, const Path &p, Colour c, float scale = 1) {
    auto layer = [&](float w, Colour shade, float dx, float dy) {
      g.setColour(shade);
      g.strokePath(p, PathStrokeType(w * scale, PathStrokeType::curved, PathStrokeType::butt),
                   AffineTransform::translation(dx * scale, dy * scale));
    };
    layer(15, c.darker(1.1f), 0, 0);
    layer(11.5f, c.darker(.12f), -.8f, -1.2f);
    layer(4, c.brighter(.6f).withAlpha(.75f), -2.2f, -3);
  }
};

// Remembers which painted plate each part of a page sits on, so controls and
// legends can print in black on a coloured plate and in white on a black one.
struct Plates final : ReferenceCountedObject {
  std::vector<std::pair<Rectangle<float>, Colour>> list;
};
inline Colour plateUnder(const Component &c) {
  auto spot = c.getLocalBounds().toFloat().getCentre();
  for (auto *p = &c; auto *parent = p->getParentComponent(); p = parent) {
    spot = parent->getLocalPoint(p, spot);
    if (auto *plates = dynamic_cast<Plates *>(parent->getProperties()["plates"].getObject()))
      for (auto it = plates->list.rbegin(); it != plates->list.rend(); ++it)
        if (it->first.contains(spot)) return it->second;
  }
  return black;
}
inline Colour inkOn(Colour plate) { return plate == black ? white : black; }

// Draws a settings page the way the front panel is drawn.
struct Print {
  Graphics &g;
  ReferenceCountedObjectPtr<Plates> plates = new Plates;
  bool coloured;
  static bool colouredFor(const Component &c);
  Print(Component &page, Graphics &graphics) : g(graphics), coloured(colouredFor(page)) {
    page.getProperties().set("plates", var(plates.get()));
  }
  void plate(Rectangle<float> r, Colour tint = black) {
    if (!coloured) tint = black;
    plates->list.push_back({r, tint});
    g.setColour(tint);
    g.fillRect(r);
    grain(g, r, tint == black ? .13f : .06f);
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(.05f), r.getTopLeft(), Colours::black.withAlpha(.10f), r.getBottomRight(), false));
    g.fillRect(r);
    if (tint == black) {
      g.setColour(white.withAlpha(.9f));
      g.drawRect(r, 1.4f);
    }
  }
  Colour inkAt(Point<float> p) const {
    for (auto it = plates->list.rbegin(); it != plates->list.rend(); ++it)
      if (it->first.contains(p)) return inkOn(it->second);
    return white;
  }
  // Each visible knob's cast shadow lies on the plate, free to spread past the
  // knob's own bounds. Call after the plates and before the lettering.
  void knobs(Component &page) {
    for (auto *child : page.getChildren())
      if (auto *k = dynamic_cast<Slider *>(child); k && k->isVisible() && k->isRotary()) {
        const auto r = k->getLookAndFeel().getSliderLayout(*k).sliderBounds + k->getPosition();
        const float size = (jmin(r.getWidth(), r.getHeight()) * .5f - 1) * .74f * 4.65f;
        sprite(g, art().knobShadow, 0, 1, 256, 256, r.toFloat().getCentre(), size, size);
      }
  }
  void text(const String &t, int x, int y, int w, int h, float size = 18, Justification j = Justification::centred,
            Colour tint = {}) {
    const Rectangle<int> r(x, y, w, h);
    g.setColour(tint.isTransparent() ? inkAt(r.toFloat().getCentre()) : tint);
    g.setFont(legend(size));
    g.drawFittedText(t, r, j, 1, .8f);
  }
  void title(const String &t, int x, int y, int w, int h) { text(t, x, y, w, h, 23); }
  // A legend in a printed box, tinted like the plate it refers to.
  void boxed(const String &t, int x, int y, int w, int h, Colour tint = {}, float size = 18) {
    const auto centre = Rectangle<int>(x, y, w, h).toFloat().getCentre();
    const auto plate = inkAt(centre) == white ? black : white;
    if (!coloured || tint.isTransparent()) tint = inkAt(centre);
    const auto font = legend(size);
    g.setColour(tint);
    g.fillRect(Rectangle<float>(textWidth(font, t) + size * .5f, size * .98f).withCentre(centre));
    g.setColour(tint == white ? plate : tint == black ? white : black);
    g.setFont(font);
    g.drawText(t, Rectangle<int>(x, y, w, h).translated(0, 1), Justification::centred, false);
  }
  void note(const String &t, int x, int y, int w, int h, float size = 14) {
    const Rectangle<int> r(x, y, w, h);
    g.setColour(inkAt(r.toFloat().getCentre()).withAlpha(.85f));
    g.setFont(body(size));
    g.drawFittedText(t, r, Justification::centred, 1, .8f);
  }
  void rule(float x1, float y1, float x2, float y2) {
    g.setColour(inkAt({(x1 + x2) * .5f, (y1 + y2) * .5f}).withAlpha(.7f));
    g.drawLine(x1, y1, x2, y2, 1.1f);
  }
  // A dark window let into the plate.
  void window(Rectangle<float> r) {
    g.setColour(Colour(0xff0b0b0c));
    g.fillRect(r);
    g.setGradientFill(ColourGradient(Colours::black, 0, r.getY(), Colours::transparentBlack, 0, r.getY() + 9, false));
    g.fillRect(r);
    g.setColour(white.withAlpha(.35f));
    g.drawRect(r, 1.f);
    plates->list.push_back({r, black});
  }
};
} // namespace Panel
const Colour base(0xff131314), panel(0xff232325), ink(Panel::white),
    gold(Panel::yellow), mint(Panel::blue), violet(Panel::purple), coral(0xffe2483a);
struct PanelDial : Slider {
  std::function<String()> routeTip;
  String getTooltip() override { return routeTip ? routeTip() : Slider::getTooltip(); }
  int detents = 0;
  // The page prints this knob's shadow.
  void visibilityChanged() override {
    if (auto *page = getParentComponent()) page->repaint();
    Slider::visibilityChanged();
  }
  PanelDial() {
    // The rendered knob frames cover this travel.
    setRotaryParameters(MathConstants<float>::pi * 7 / 6, MathConstants<float>::pi * 17 / 6, true);
    setWantsKeyboardFocus(true);
    setMouseClickGrabsKeyboardFocus(false);
  }
  bool keyPressed(const KeyPress &key) override {
    if (detents > 1 && !key.getModifiers().isAnyModifierKeyDown()) {
      const bool up = key == KeyPress::rightKey || key == KeyPress::upKey;
      if (up || key == KeyPress::leftKey || key == KeyPress::downKey) {
        if (!isEnabled()) return false;
        // JUCE sends the slider value on an arrow press without a drag.
        // Give the host one complete gesture per step, skipping end stops.
        if (up ? getValue() >= getMaximum() : getValue() <= getMinimum()) return true;
        if (!isMouseButtonDown()) {
          ScopedDragNotification gesture(*this);
          return Slider::keyPressed(key);
        }
      }
    }
    return Slider::keyPressed(key);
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
    setClickingTogglesState(true);
  }
  void paintButton(Graphics &g, bool hover, bool) override {
    const auto r = getLocalBounds().toFloat().reduced(1);
    g.setColour(Panel::white.withAlpha(hover || hasKeyboardFocus(true) ? 1.f : .8f));
    g.drawRect(r, 1.3f);
    const Colour swatches[]{Panel::yellow, Panel::blue, Panel::green, Panel::purple};
    const float w = (r.getWidth() - 8) / 4;
    for (int i = 0; i < 4; ++i) {
      g.setColour(getToggleState() ? swatches[i] : Colour(0xff47474b));
      g.fillRect(r.getX() + 4 + w * i, r.getY() + 4, w - 1, r.getHeight() - 8);
    }
  }
};
struct Skin final : LookAndFeel_V4 {
  Panel::SharedArt pictures;
  bool graphite = false;
  Skin() {
    // Plain text anywhere, including native-sized helpers, uses the body face.
    setDefaultSansSerifTypeface(pictures->barlow);
    LookAndFeel::getDefaultLookAndFeel().setDefaultSansSerifTypeface(pictures->barlow);
    setColour(Label::textColourId, ink);
    setColour(Slider::textBoxTextColourId, ink);
    setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour(Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour(PopupMenu::backgroundColourId, base);
    setColour(PopupMenu::textColourId, ink);
    setColour(PopupMenu::highlightedBackgroundColourId, Panel::blue);
    setColour(TextEditor::backgroundColourId, Colour(0xfff4f1ea));
    setColour(TextEditor::textColourId, Colour(0xff141416));
    setColour(TextEditor::highlightColourId, Panel::blue);
    setColour(TextEditor::highlightedTextColourId, Colour(0xff141416));
    setColour(TextEditor::outlineColourId, Colours::black);
    setColour(TextEditor::focusedOutlineColourId, Colours::black);
    setColour(CaretComponent::caretColourId, Colour(0xff141416));
  }
  static Colour focus() { return Colour(0xffffb03a); }
  static void triangle(Graphics &g, Point<float> c, float size, float turns) {
    Path p;
    p.addTriangle(-size, -size * .62f, size, -size * .62f, 0, size * .75f);
    g.fillPath(p, AffineTransform::rotation(turns * MathConstants<float>::twoPi).translated(c));
  }

  // Menus read like the printed boxes: solid black, white lettering.
  void drawComboBox(Graphics &g, int w, int h, bool pressed, int, int, int, int, ComboBox &c) override {
    const auto box = Rectangle<float>(0, 0, float(w), float(h)).reduced(.75f);
    const bool lifted = pressed || c.isMouseOver(true);
    const float alpha = c.isEnabled() ? 1.f : .4f;
    g.setColour(Colour(lifted ? 0xff262628 : 0xff0c0c0d));
    g.fillRect(box);
    g.setColour(c.hasKeyboardFocus(true) ? focus() : Panel::white.withAlpha((lifted ? .95f : .55f) * alpha));
    g.drawRect(box, 1.2f);
    g.setColour(Panel::white.withAlpha(alpha));
    triangle(g, {w - 13.f, h * .5f}, 4.2f, 0);
  }
  Font getComboBoxFont(ComboBox &c) override { return Panel::legend(c.getHeight() > 29 ? 19.f : 17.5f); }
  void positionComboBoxText(ComboBox &c, Label &l) override {
    l.setBounds(7, 1, c.getWidth() - 27, c.getHeight() - 1);
    l.setFont(getComboBoxFont(c));
    l.setMinimumHorizontalScale(.72f);
  }
  void drawLabel(Graphics &g, Label &l) override {
    if (l.isBeingEdited()) return;
    auto *slider = dynamic_cast<Slider *>(l.getParentComponent());
    const auto shade = slider ? Panel::inkOn(Panel::plateUnder(*slider)) : ink;
    g.setColour(shade.withAlpha(l.isEnabled() ? 1.f : .45f));
    const auto font = slider ? Panel::body(jmin(15.5f, l.getHeight() * .86f)) : l.getFont();
    g.setFont(font);
    g.drawFittedText(l.getText(), l.getLocalBounds(), slider ? Justification::centred : l.getJustificationType(), 1,
                     l.getMinimumHorizontalScale());
  }

  // Buttons are printed boxes. Switched on, the box fills in.
  static bool isArrow(const String &t) { return t == "<" || t == ">"; }
  void drawButtonBackground(Graphics &g, Button &b, const Colour &, bool hover, bool down) override {
    const auto shade = Panel::inkOn(Panel::plateUnder(b)).withMultipliedAlpha(b.isEnabled() ? 1.f : .35f);
    const auto box = b.getLocalBounds().toFloat().reduced(.75f);
    const bool on = b.getToggleState();
    if (on || down) {
      g.setColour(shade);
      g.fillRect(box);
    } else if (hover) {
      g.setColour(shade.withMultipliedAlpha(.16f));
      g.fillRect(box);
    }
    g.setColour(b.hasKeyboardFocus(true) ? focus() : shade.withMultipliedAlpha(hover || on ? 1.f : .8f));
    g.drawRect(box, 1.3f);
  }
  void drawButtonText(Graphics &g, TextButton &b, bool, bool down) override {
    const auto plate = Panel::plateUnder(b);
    const bool filled = b.getToggleState() || down;
    g.setColour((filled ? plate : Panel::inkOn(plate)).withMultipliedAlpha(b.isEnabled() ? 1.f : .4f));
    const auto r = b.getLocalBounds();
    if (isArrow(b.getButtonText())) {
      triangle(g, r.toFloat().getCentre(), 5.5f, b.getButtonText() == "<" ? .25f : -.25f);
      return;
    }
    g.setFont(Panel::legend(jmin(19.f, r.getHeight() * .66f)));
    g.drawFittedText(b.getButtonText(), r.reduced(5, 0).translated(0, 1), Justification::centred, 1, .75f);
  }
  // Options are a lamp and a legend.
  void drawToggleButton(Graphics &g, ToggleButton &b, bool hover, bool) override {
    const float y = b.getHeight() * .5f;
    const auto shade = Panel::inkOn(Panel::plateUnder(b)).withMultipliedAlpha(b.isEnabled() ? 1.f : .4f);
    if (hover) {
      g.setColour(shade.withMultipliedAlpha(.10f));
      g.fillRect(b.getLocalBounds().toFloat().reduced(0, y - 13));
    }
    Panel::drawLed(g, {14, y}, Colour(0xffff2a18), b.getToggleState(), 5.6f);
    g.setColour(shade);
    g.setFont(Panel::legend(17.5f));
    g.drawFittedText(b.getButtonText(), 27, 1, b.getWidth() - 28, b.getHeight(), Justification::centredLeft, 1, .72f);
    if (b.hasKeyboardFocus(true)) {
      g.setColour(focus());
      g.drawRect(b.getLocalBounds().toFloat().reduced(0, y - 13), 1.3f);
    }
  }

  // A short slot with a black cap, like the sustain sliders on their side.
  void drawLinearSlider(Graphics &g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider &s) override {
    const auto shade = Panel::inkOn(Panel::plateUnder(s)).withMultipliedAlpha(s.isEnabled() ? 1.f : .4f);
    const float cy = y + h * .5f, reach = jmin(9.f, h * .32f);
    for (int i = 0; i <= 10; ++i) {
      const float tick = x + w * i / 10.f, half = i % 5 ? reach * .62f : reach;
      g.setColour(shade.withMultipliedAlpha(i % 5 ? .5f : .95f));
      g.drawLine(tick, cy - half, tick, cy + half, i % 5 ? 1.f : 1.4f);
    }
    g.setColour(Panel::plateUnder(s));
    g.fillRect(float(x - 2), cy - 3.5f, w + 4.f, 7.f);
    g.setColour(Colours::black);
    g.fillRoundedRectangle(x - 3.f, cy - 2.2f, w + 6.f, 4.4f, 2);
    g.setColour(Colours::white.withAlpha(.16f));
    g.drawRoundedRectangle(x - 3.f, cy - 2.2f, w + 6.f, 4.4f, 2, .7f);
    const auto cap = Rectangle<float>(13, jmin(24.f, h - 12.f)).withCentre({pos, cy});
    for (int i = 3; i > 0; --i) {
      g.setColour(Colours::black.withAlpha(.16f));
      g.fillRoundedRectangle(cap.expanded(float(i)).translated(-1, 2), 3);
    }
    g.setGradientFill(ColourGradient(Colour(0xff55555a), cap.getX(), 0, Colour(0xff1c1c1e), cap.getRight(), 0, false));
    g.fillRoundedRectangle(cap, 2);
    g.setColour(s.hasKeyboardFocus(true) ? focus() : Colours::white.withAlpha(s.isEnabled() ? 1.f : .5f));
    g.fillRect(cap.getCentreX() - .9f, cap.getY() + 1.5f, 1.8f, cap.getHeight() - 3);
  }
  int getSliderThumbRadius(Slider &) override { return 11; }
  Label *createSliderTextBox(Slider &s) override {
    auto *l = LookAndFeel_V4::createSliderTextBox(s);
    for (int id : {Label::backgroundColourId, Label::outlineColourId}) l->setColour(id, Colours::transparentBlack);
    l->setColour(TextEditor::backgroundColourId, Colour(0xfff4f1ea));
    l->setColour(TextEditor::textColourId, Colour(0xff141416));
    l->setFont(Panel::body(15));
    return l;
  }
  void drawRotarySlider(Graphics &g, int x, int y, int w, int h, float value, float start, float end, Slider &s) override {
    const Point<float> c(x + w * .5f, y + h * .5f);
    const float radius = jmin(w, h) * .5f - 1, knob = radius * .74f;
    const auto shade = Panel::inkOn(Panel::plateUnder(s));
    auto *control = dynamic_cast<PanelDial *>(&s);
    const int stops = control && control->detents > 1 ? control->detents - 1 : 10;
    g.setColour(shade);
    for (int i = 0; i <= stops; ++i) {
      const float a = start + (end - start) * i / stops;
      g.drawLine({c.getPointOnCircumference(knob * 1.13f, a), c.getPointOnCircumference(radius, a)}, radius < 22 ? 1.f : 1.3f);
    }
    const float size = knob * 2 * 96 / 86;
    Panel::sprite(g, Panel::art().knob, jlimit(0, 99, roundToInt(value * 99)), 10, 168, 168, c, size, size);
    const float dot = jmax(3.4f, knob * .25f);
    g.setColour(Colours::white);
    g.fillEllipse(Rectangle<float>(dot, dot).withCentre(c.getPointOnCircumference(knob * .736f, start + value * (end - start))));
    if (!s.isEnabled()) {
      g.setColour(Colours::black.withAlpha(.4f));
      g.fillEllipse(Rectangle<float>(knob * 2, knob * 2).withCentre(c));
    }
    if (s.hasKeyboardFocus(true)) Panel::ring(g, c, knob * 1.08f, focus(), 2);
  }

  Font getPopupMenuFont() override { return Panel::body(16); }
  void drawPopupMenuBackground(Graphics &g, int w, int h) override {
    const Rectangle<float> r(0, 0, float(w), float(h));
    g.fillAll(base);
    Panel::grain(g, r, .09f);
    g.setColour(Panel::white.withAlpha(.85f));
    g.drawRect(r, 1.3f);
  }
  int getPopupMenuBorderSize() override { return 5; }
  void drawPopupMenuSectionHeader(Graphics &g, const Rectangle<int> &r, const String &t) override {
    g.setColour(Panel::yellow);
    g.setFont(Panel::legend(18));
    g.drawFittedText(t, r.reduced(13, 0), Justification::centredLeft, 1);
  }
  void drawPopupMenuItem(Graphics &g, const Rectangle<int> &r, bool separator, bool active, bool highlighted, bool ticked,
                         bool subMenu, const String &t, const String &, const Drawable *, const Colour *) override {
    if (separator) {
      g.setColour(Panel::white.withAlpha(.3f));
      g.fillRect(r.reduced(12, 0).withSizeKeepingCentre(r.getWidth() - 24, 1));
      return;
    }
    const bool lit = highlighted && active;
    if (lit) {
      g.setColour(Panel::blue);
      g.fillRect(r.reduced(4, 0));
    }
    if (ticked) Panel::drawLed(g, {r.getX() + 15.f, r.getCentreY() + .5f}, Colour(0xffff2a18), true, 4);
    g.setColour((lit ? Panel::black : Panel::white).withAlpha(active ? 1.f : .4f));
    g.setFont(getPopupMenuFont());
    g.drawFittedText(t, r.withTrimmedLeft(27).withTrimmedRight(subMenu ? 24 : 10), Justification::centredLeft, 1, .8f);
    if (subMenu) triangle(g, {r.getRight() - 14.f, float(r.getCentreY())}, 4.5f, -.25f);
  }
  void drawCornerResizer(Graphics &g, int w, int h, bool over, bool) override {
    g.setColour(Panel::white.withAlpha(over ? .9f : .45f));
    for (float d : {4.f, 8.f, 12.f}) g.drawLine(w - d, float(h) - 2, float(w) - 2, h - d, 1.2f);
  }
};
inline bool Panel::Print::colouredFor(const Component &c) {
  auto *skin = dynamic_cast<Skin *>(&c.getLookAndFeel());
  return skin && !skin->graphite;
}
// Which keys the host is holding down. The audio thread writes, the window
// reads. A strike is kept until it has been seen, however short the note.
struct PlayedKeys {
  std::array<std::atomic<uint64_t>, 2> held{}, struck{};
  // Overlapping notes each hold their key, as in MidiBridge. Audio thread only.
  std::array<std::array<uint16_t, 128>, 16> depth{};
  std::array<uint32_t, 128> holders{};
  static uint64_t bit(int n) { return uint64_t(1) << (n & 63); }
  void press(int channel, int n) noexcept {
    if (depth[size_t(channel)][size_t(n)] == UINT16_MAX) return;
    ++depth[size_t(channel)][size_t(n)];
    ++holders[size_t(n)];
    held[size_t(n >> 6)].fetch_or(bit(n));
    struck[size_t(n >> 6)].fetch_or(bit(n));
  }
  void lift(int channel, int n) noexcept {
    auto &d = depth[size_t(channel)][size_t(n)];
    if (!d) return;
    --d;
    if (--holders[size_t(n)] == 0) held[size_t(n >> 6)].fetch_and(~bit(n));
  }
  void clear() noexcept {
    depth = {};
    holders = {};
    for (auto &w : held) w.store(0);
  }
  std::bitset<128> look() noexcept {
    std::bitset<128> all;
    for (size_t i = 2; i-- > 0;) all = (all << 64) | std::bitset<128>(held[i].load() | struck[i].exchange(0));
    return all;
  }
};
struct Keys final : MidiKeyboardComponent {
  const Image ebony=ImageCache::getFromMemory(InstrumentArt::BlackKey_png,InstrumentArt::BlackKey_pngSize);
  bool letters = false; // Print the computer keys that play each note.
  int octave = 0;
  MidiKeyboardState &notes;
  Keys(MidiKeyboardState &s) : MidiKeyboardComponent(s, horizontalKeyboard), notes(s) {
    setAvailableRange(36, 84);
    setScrollButtonsVisible(false);
    clearKeyMappings();
    setKeyPressBaseOctave(4);
    String codes = "awsedftgyhujk";
    for (int i = 0; i < codes.length(); ++i)
      setKeyPressForNote(KeyPress(codes[i]), i);
    setBlackNoteWidthProportion(.536f);
    setBlackNoteLengthProportion(.6f);
    setColour(mouseOverKeyOverlayColourId, Colours::transparentBlack);
  }
  // A pressed black key moves its shadow, which reaches past the key.
  std::bitset<128> held, played;
  void timerCallback() override {
    std::bitset<128> now;
    for (int n = getRangeStart(); n <= getRangeEnd(); ++n) now[size_t(n)] = isNoteOn(n);
    if (now != held) repaint();
    held = now;
    MidiKeyboardComponent::timerCallback();
  }
  // Notes that reach the instrument from the host move the keys too.
  void follow(PlayedKeys &host) {
    const auto now = host.look();
    if (now != played) repaint();
    played = now;
  }
  void letGo() { focusLost(focusChangedDirectly); }
  bool isNoteOn(int n) const { return notes.isNoteOnForChannels(getMidiChannelsToDisplay(), n); }
  void shift(int steps) {
    letGo(); // A held letter would otherwise release a different note.
    octave = jlimit(-2, 2, octave + steps);
    setAvailableRange(36 + 12 * octave, 84 + 12 * octave);
    setLowestVisibleKey(36 + 12 * octave);
    setKeyPressBaseOctave(4 + octave);
  }
  void drawWhiteNote(int n, Graphics &g, Rectangle<float> r, bool down,
                     bool over, Colour, Colour) override {
    down |= played[size_t(n)];
    const float u = r.getWidth() / 112;
    g.setColour(Colour(0xff0d0d0e));
    g.fillRect(r);
    auto key = r.reduced(1.6f * u, 0).withTrimmedBottom((down ? 2 : 10) * u);
    Path shape;
    shape.addRoundedRectangle(key.getX(), key.getY(), key.getWidth(), key.getHeight(), 7 * u, 7 * u, false, false, true, true);
    // Front edge, then the top surface.
    g.setColour(Colour(0xffa19e98));
    g.fillPath(shape, AffineTransform::translation(0, (down ? 1 : 7) * u));
    g.setGradientFill(ColourGradient(Colour(down ? 0xffdcdad5 : 0xfff3f2ee), 0, key.getY(),
                                     Colour(down ? 0xffd2d0ca : 0xffe9e7e2), 0, key.getBottom(), false));
    g.fillPath(shape);
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(down ? .62f : .46f), 0, r.getY(),
                                     Colours::transparentBlack, 0, r.getY() + 74 * u, false));
    g.fillRect(key.withHeight(74 * u));
    g.setColour(Colours::white.withAlpha(.8f));
    g.fillRect(key.withWidth(2 * u).withTrimmedBottom(9 * u));
    g.setColour(Colours::black.withAlpha(.16f));
    g.fillRect(key.withLeft(key.getRight() - 3 * u).withTrimmedBottom(9 * u));
    if (over && !down) {
      g.setColour(Colours::black.withAlpha(.045f));
      g.fillPath(shape);
    }
    if (letters && n >= 48 && n <= 60) {
      g.setColour(base);
      g.setFont(Panel::legend(18));
      g.drawText(String("AWSEDFTGYHUJK").substring(n - 48, n - 47),
                 r.removeFromBottom(46).removeFromTop(20), Justification::centred);
    }
  }
  void drawBlackNote(int n, Graphics &g, Rectangle<float> r, bool down,
                     bool over, Colour) override {
    down |= played[size_t(n)];
    const float u = r.getWidth() / 60;
    // The render includes its own shadow around the key.
    auto sheet = Rectangle<float>(110 * u, r.getHeight() * 440 / 384).withCentre(r.getCentre());
    if (down) sheet = sheet.translated(0, 6 * u);
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.setOpacity(1);
    {
      Graphics::ScopedSaveState save(g);
      g.reduceClipRegion(sheet.withTop(r.getY()).getSmallestIntegerContainer());
      g.drawImage(ebony, sheet);
    }
    if (down || over) {
      g.setColour(down ? Colours::black.withAlpha(.38f) : Colours::white.withAlpha(.05f));
      g.fillRoundedRectangle(r.reduced(3 * u, 0), 4 * u);
    }
    if (letters && n >= 48 && n <= 60) {
      g.setColour(ink);
      g.setFont(Panel::legend(17));
      g.drawText(String("AWSEDFTGYHUJK").substring(n - 48, n - 47),
                 r.removeFromBottom(25), Justification::centred);
    }
  }
};
} // namespace
