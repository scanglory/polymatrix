#pragma once
#include "Controls.h"
#include "Matrix.h"

namespace {
struct PatchPanel final : Component {
  struct Edit {
    int id;
    float before, after;
  };
  std::vector<Edit> past, future;
  float initial = 0;
  int lastY = 0;
  int hoverCable = -1;
  std::array<Path, 72> paths;
  TextButton undo{"Undo"}, redo{"Redo"};
  const std::array<String, 6> src{"Sine LFO", "Triangle LFO", "Filter env",
                                  "Amp env",  "Mod wheel",    "Pitch bend"};
  const std::array<String, 12> dst{
      "Pitch 1", "Pitch 2", "Pitch 3", "Pitch 4", "Pulse width", "Drive",
      "Cutoff",  "Spacing", "Res 1",   "Res 2",   "Delay mix",   "Feedback"};
  const std::array<Colour, 6> colors{violet, Colour(0xff93b3ec), mint, gold,
                                     coral,  Colour(0xffe796c6)};
  std::function<float(int)> read;
  std::function<void(int, float)> write;
  std::function<void(int, bool)> gesture;
  std::array<float, 72> values{};
  int source = 0, target = 6, editing = -1, dragSource = -1;
  Point<float> pointer;
  Slider amount;
  TextButton remove{"Disconnect"}, invert{"Invert"};
  struct Jack final : Button {
    PatchPanel &panel;
    int index;
    bool output;
    Jack(PatchPanel &p, int i, bool out)
        : Button((out ? p.src[i] : p.dst[i])), panel(p), index(i), output(out) {
      setMouseClickGrabsKeyboardFocus(false);
      setTitle((out ? "Source " : "Destination ") + getName());
      onClick = [this] {
        if (output) {
          panel.source = index;
          panel.select();
        } else
          panel.connect(index);
      };
    }
    void mouseDrag(const MouseEvent &event) override {
      Button::mouseDrag(event);
      if (output && event.getDistanceFromDragStart() > 4) {
        panel.dragSource = index;
        panel.pointer = event.getEventRelativeTo(&panel).position;
        panel.repaint();
      }
    }
    void mouseUp(const MouseEvent &event) override {
      Button::mouseUp(event);
      if (output && panel.dragSource == index) {
        auto pt = event.getEventRelativeTo(&panel).getPosition();
        panel.dragSource = -1;
        for (int j = 0; j < 12; j++)
          if (panel.jacks[6 + j]->getBounds().contains(pt)) {
            panel.source = index;
            panel.connect(j);
            break;
          }
        panel.repaint();
      }
    }
    void paintButton(Graphics &g, bool hover, bool down) override {
      int highlight = panel.highlighted();
      bool selected = index == (output ? highlight / 12 : highlight % 12);
      if (!output && panel.dragSource >= 0)
        selected = getBounds().contains(panel.pointer.toInt());
      Colour c =
          panel.colors[output ? index
                              : (panel.dragSource >= 0 ? panel.dragSource
                                                       : highlight / 12)];
      float x = getWidth() * .5f, y = output ? 38.f : 35.f;
      bool connected = false;
      for (int k = 0; k < 72; k++)
        if (panel.values[k] != 0 && index == (output ? k / 12 : k % 12)) {
          connected = true;
          if (!output && (!selected || panel.values[highlight] == 0))
            c = panel.colors[k / 12];
        }
      auto disc = [&](float radius) {
        return Rectangle<float>(radius * 2, radius * 2).withCentre({x, y});
      };
      g.setColour(Colours::black.withAlpha(.55f));
      g.fillEllipse(disc(16).translated(1, 2));
      if (selected || hover || hasKeyboardFocus(true)) {
        g.setColour(hasKeyboardFocus(true) ? ink : c);
        g.drawEllipse(disc(18), 2);
      }
      Path nut;
      nut.addPolygon({x, y}, 6, 16, 0);
      g.setGradientFill(metal(x - 13, x + 13));
      g.fillPath(nut);
      g.setColour(Colour(0xff17191c));
      g.fillEllipse(disc(12.7f));
      g.setGradientFill(ColourGradient(Colour(0xfff4f4ed), x, y - 11,
                                       Colour(0xff525157), x, y + 10, false));
      g.fillEllipse(disc(11.7f));
      g.setGradientFill(ColourGradient(Colour(0xff202329), x, y - 9,
                                       Colour(0xff999da0), x, y + 9, false));
      g.fillEllipse(disc(9.5f));
      g.setColour(Colour(0xff060709));
      g.fillEllipse(disc(7));
      if (connected || (output && panel.dragSource == index)) {
        Graphics::ScopedSaveState save(g);
        g.addTransform(
            AffineTransform::scale(1, output ? 1.f : -1.f).translated(x, y));
        plug(g, c);
      }
      g.setColour(selected || hover ? c.brighter(.35f) : ink);
      g.setFont(FontOptions(13, Font::bold));
      g.drawFittedText(getName(), 0, output ? 0 : 56, getWidth(), 18,
                       Justification::centred, 1);
    }
  };
  static ColourGradient metal(float left, float right) {
    ColourGradient m(Colour(0xff515459), left, 0, Colour(0xff3d4046), right, 0,
                     false);
    m.addColour(.14, Colour(0xffa9a8a4));
    m.addColour(.31, Colour(0xfff7f4e9));
    m.addColour(.5, Colour(0xffaaa9a4));
    m.addColour(.72, Colour(0xff62666c));
    m.addColour(.91, Colour(0xffd4d3ca));
    return m;
  }
  static void plug(Graphics &g, Colour c) {
    // Local origin is the jack centre. The flexible lead exits at y=34.
    g.setColour(Colours::black.withAlpha(.6f));
    g.fillRoundedRectangle(-8, -6, 21, 36, 7);
    g.setGradientFill(metal(-10, 10));
    g.fillRoundedRectangle(-10, -8, 20, 18, 7);
    g.setColour(Colour(0xff16181a));
    for (int i = 0; i < 3; ++i)
      g.fillRect(-9, -2 + i * 3, 18, 1);
    auto rubber = [&](float r, Colour tint) {
      ColourGradient coat(tint.darker(1.2f), -r, 0, tint.darker(1.5f), r, 0,
                          false);
      coat.addColour(.24, tint.brighter(.35f));
      coat.addColour(.48, tint);
      coat.addColour(.85, tint.darker(.8f));
      g.setGradientFill(coat);
    };
    rubber(9, c);
    g.fillRoundedRectangle(-9, 6, 18, 15, 3);
    g.setGradientFill(metal(-9, 9));
    g.fillRect(-9, 17, 18, 2);
    rubber(6, c.darker(.35f));
    g.fillRoundedRectangle(-6, 20, 12, 16, 3);
    for (int i = 0; i < 4; ++i) {
      rubber(7 - i * .45f, c);
      g.fillRoundedRectangle(-7 + i * .45f, 20.f + i * 3.6f, 14 - i * .9f, 2.5f,
                             1);
    }
  }
  OwnedArray<Jack> jacks;
  int slot() const { return source * 12 + target; }
  PatchPanel() {
    for (int k = 0; k < 18; k++)
      addAndMakeVisible(jacks.add(new Jack(*this, k < 6 ? k : k - 6, k < 6)));
    setMouseClickGrabsKeyboardFocus(false);
    for (auto *b : {&undo, &redo, &remove, &invert}) {
      addAndMakeVisible(b);
      b->setMouseClickGrabsKeyboardFocus(false);
    }
    undo.onClick = [this] { replay(false); };
    redo.onClick = [this] { replay(true); };
    addAndMakeVisible(amount);
    amount.setMouseClickGrabsKeyboardFocus(false);
    amount.setTitle("Bipolar modulation depth");
    amount.setSliderStyle(Slider::LinearHorizontal);
    amount.setRange(-100, 100, .1);
    amount.setTextValueSuffix("%");
    amount.setTextBoxStyle(Slider::TextBoxRight, false, 75, 28);
    amount.setDoubleClickReturnValue(true, 0);
    amount.onDragStart = [this] { begin(); };
    amount.onDragEnd = [this] { finish(); };
    amount.onValueChange = [this] { change(float(amount.getValue() * .01)); };
    invert.onClick = [this] { change(-values[slot()]); };
    remove.onClick = [this] { change(0); };
    select();
  }
  int highlighted() const {
    return hoverCable >= 0 && editing < 0 ? hoverCable : slot();
  }
  void clearHistory() {
    past.clear();
    future.clear();
    hoverCable = -1;
    select();
  }
  void remember(int id, float old, float v) {
    if (old == v)
      return;
    if (past.size() >= 128)
      past.erase(past.begin());
    past.push_back({id, old, v});
    future.clear();
  }
  void replay(bool forward) {
    auto &from = forward ? future : past, &to = forward ? past : future;
    if (editing >= 0 || from.empty())
      return;
    auto e = from.back();
    from.pop_back();
    to.push_back(e);
    source = e.id / 12;
    target = e.id % 12;
    change(forward ? e.after : e.before, false);
  }
  void begin() {
    editing = slot();
    lastY = 0;
    initial = values[editing];
    if (gesture)
      gesture(editing, true);
  }
  void finish() {
    if (editing < 0)
      return;
    if (gesture)
      gesture(editing, false);
    remember(editing, initial, values[editing]);
    editing = -1;
    select();
  }
  int hitCable(Point<float> pt) const {
    int best = -1;
    float limit = 7;
    for (int k = 0; k < 72; ++k)
      if (values[k] != 0) {
        Point<float> nearest;
        paths[k].getNearestPoint(pt, nearest);
        float d = nearest.getDistanceFrom(pt);
        if (d < limit) {
          best = k;
          limit = d;
        }
      }
    return best;
  }
  void hover(int id) {
    if (hoverCable == id)
      return;
    hoverCable = id;
    setMouseCursor(id < 0 ? MouseCursor::NormalCursor
                          : MouseCursor::UpDownResizeCursor);
    repaint();
  }
  void mouseMove(const MouseEvent &e) override { hover(hitCable(e.position)); }
  void mouseExit(const MouseEvent &) override { hover(-1); }
  void mouseDown(const MouseEvent &e) override {
    int id = hitCable(e.position);
    if (id < 0 || editing >= 0)
      return;
    source = id / 12;
    target = id % 12;
    select();
    begin();
  }
  void pull(int dy, bool fine) {
    float v = values[editing] - (dy - lastY) * (fine ? .001f : .01f);
    lastY = dy;
    change(std::clamp(std::round(v * 1000.f) * .001f, -1.f, 1.f));
  }
  void mouseDrag(const MouseEvent &e) override {
    if (editing >= 0)
      pull(e.getDistanceFromDragStartY(), e.mods.isShiftDown());
  }
  void mouseUp(const MouseEvent &e) override {
    finish();
    hover(hitCable(e.position));
  }
  void change(float v, bool record = true) {
    int id = editing >= 0 ? editing : slot();
    if (record && editing < 0)
      remember(id, values[id], v);
    if (gesture && editing < 0)
      gesture(id, true);
    if (write)
      write(id, v);
    if (gesture && editing < 0)
      gesture(id, false);
    values[id] = v;
    select();
  }
  void connect(int j) {
    target = j;
    if (values[slot()] == 0)
      change(.25f);
    else
      select();
  }
  void select() {
    float v = values[slot()];
    undo.setEnabled(!past.empty() && editing < 0);
    redo.setEnabled(!future.empty() && editing < 0);
    if (!amount.isMouseButtonDown())
      amount.setValue(v * 100, dontSendNotification);
    amount.setColour(Slider::trackColourId, colors[source]);
    remove.setEnabled(v != 0);
    invert.setEnabled(v != 0);
    repaint();
  }
  void refresh() {
    if (!read || !isVisible())
      return;
    bool dirty = false;
    for (int k = 0; k < 72; ++k)
      if (k != editing) {
        float v = read(k);
        if (values[k] != v) {
          values[k] = v;
          dirty = true;
        }
      }
    if (dirty)
      select();
  }
  void resized() override {
    int w = getWidth() - 24;
    for (int k = 0; k < 18; ++k) {
      int n = k < 6 ? 6 : 12, i = k < 6 ? k : k - 6;
      jacks[k]->setBounds(12 + w * i / n, k < 6 ? 4 : 155,
                          w * (i + 1) / n - w * i / n, 78);
    }
    for (int k = 0; k < 72; ++k) {
      auto &p = paths[k];
      p.clear();
      float x = jacks[k / 12]->getBounds().getCentreX(),
            y = jacks[6 + k % 12]->getBounds().getCentreX();
      p.startNewSubPath(x, 75);
      float bend = 36 + float((k * 17) % 41);
      p.cubicTo(x, 75 + bend, y, 156 - (84 - bend), y, 156);
    }
    amount.setBounds(242, 241, getWidth() - 629, 34);
    undo.setBounds(getWidth() - 375, 242, 64, 31);
    redo.setBounds(getWidth() - 303, 242, 64, 31);
    invert.setBounds(getWidth() - 230, 242, 84, 31);
    remove.setBounds(getWidth() - 137, 242, 120, 31);
  }
  void paintOverChildren(Graphics &g) override {
    if (dragSource < 0)
      return;
    Graphics::ScopedSaveState save(g);
    g.addTransform(
        AffineTransform::scale(1, -1).translated(pointer.x, pointer.y));
    g.setGradientFill(metal(-3, 3));
    g.fillRoundedRectangle(-3, -24, 6, 19, 2);
    g.setColour(base);
    g.fillRect(-3, -20, 6, 2);
    plug(g, colors[dragSource]);
  }
  void paint(Graphics &g) override {
    g.setGradientFill(ColourGradient(Colour(0xff353b43), 0, 0,
                                     Colour(0xff1b1f25), 0, 238, false));
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 9);
    g.setColour(Colours::white.withAlpha(.15f));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 9, 1);
    g.setColour(Colour(0xff0f1115));
    g.drawHorizontalLine(233, 10, getWidth() - 10);
    g.setColour(Colour(0xff40444a));
    g.drawHorizontalLine(234, 10, getWidth() - 10);
    auto cable = [&](int s, const Path &p, bool selected) {
      auto c = colors[s];
      if (!selected)
        c = c.darker(.18f);
      auto layer = [&](float width, Colour shade, float dx, float dy) {
        g.setColour(shade);
        g.strokePath(p,
                     PathStrokeType(width, PathStrokeType::curved,
                                    PathStrokeType::rounded),
                     AffineTransform::translation(dx, dy));
      };
      layer(13, Colours::black.withAlpha(.18f), 2, 5);
      layer(10, Colours::black.withAlpha(.4f), 1, 3);
      layer(9, c.darker(1.65f), 0, 0);
      layer(7.6f, c.darker(.58f), 0, -.5f);
      layer(5.8f, c, -.5f, -1);
      layer(2.1f, c.brighter(selected ? .9f : .42f), -1, -2);
      layer(.8f, Colours::white.withAlpha(selected ? .45f : .17f), -1, -2);
    };
    for (int pass = 0; pass < 2; ++pass)
      for (int k = 0; k < 72; ++k)
        if (values[k] != 0 && int(k == highlighted()) == pass)
          cable(k / 12, paths[k], pass);
    for (int k = 0; k < 72; ++k)
      if (values[k] < 0) {
        auto pt = paths[k].getPointAlongPath(paths[k].getLength() * .80f);
        auto mark = Rectangle<float>(15, 15).withCentre(pt);
        g.setColour(base);
        g.fillEllipse(mark);
        g.setColour(colors[k / 12]);
        g.drawEllipse(mark, 1.25f);
        g.setColour(ink);
        g.fillRect(pt.x - 4, pt.y - 1, 8.f, 2.f);
      }
    if (dragSource >= 0) {
      Path line;
      float x = jacks[dragSource]->getBounds().getCentreX();
      line.startNewSubPath(x, 75);
      line.cubicTo(x, 152, pointer.x, pointer.y - 64, pointer.x,
                   pointer.y - 34);
      cable(dragSource, line, true);
    } else if (std::none_of(values.begin(), values.end(),
                            [](float v) { return v != 0; })) {
      g.setColour(ink.withAlpha(.8f));
      g.setFont(FontOptions(14));
      g.drawText("Drag a source to a destination, or click each in turn", 12,
                 90, getWidth() - 24, 50, Justification::centred);
    }
    g.setColour(ink);
    g.setFont(FontOptions(14, Font::bold));
    g.drawText(src[source] + "  >  " + dst[target], 16, 240, 166, 34,
               Justification::centredLeft);
    g.setColour(colors[source]);
    g.drawText("Depth", 184, 240, 54, 34, Justification::centredRight);
  }
};
} // namespace
