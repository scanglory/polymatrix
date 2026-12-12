#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
namespace {
using namespace juce;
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
} // namespace
