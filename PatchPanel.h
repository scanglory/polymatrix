#pragma once
#include "Controls.h"
#include "Matrix.h"

namespace {
struct PatchPanel final : Component, public TooltipClient, private Timer {
  struct Edit {
    int id;
    float before, after;
    int previous = -1;
  };
  std::vector<Edit> past, future;
  float initial = 0;
  int lastY = 0;
  int hoverCable = -1;
  std::array<Path, 72> paths;
  TextButton undo{"Undo"}, redo{"Redo"};
  const std::array<String, 6> src{"Main LFO", "Aux LFO",   "Filter env",
                                  "Amp env",  "Mod wheel", "Pitch bend"};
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
  int lifted = -1, swinging = -1;
  bool liftingSource = false, seatedSource = false;
  static int endJack(int id, bool upper) { return upper ? id / 12 : 6 + id % 12; }
  double seatedAt = 0;
  float swingX = 0, contact = 0;
  // Keep the rubber tangent to both sleeves. Only the free span swings.
  static void flex(Path &p, float x, float top, float y, float bottom,
                   float waist, float sway) {
    const float radius = std::min(32.f, .22f * std::abs(y-x) + 8.f);
    const float run = std::clamp((y-x)*.32f,-radius,radius);
    const float a = std::max(top+12.f,waist);
    const float b = std::min(bottom-12.f,waist);
    const float left = x+run+sway, right = y-run+sway;
    const float mid = (left+right)*.5f;
    const float rise = (b-a)*.25f;
    p.startNewSubPath(x,top);
    p.cubicTo(x,top+(a-top)*.78f,left,a-rise,mid,(a+b)*.5f);
    p.cubicTo(right,b+rise,y,b+(bottom-b)*.22f,y,bottom);
  }
  // The sleeve ends remain pinned. Two bending modes dissipate over 420 ms.
  void shapeLead(int k, float seconds) {
    auto &p = paths[k];
    p.clear();
    float x = jacks[k / 12]->getBounds().getCentreX();
    float y = jacks[6 + k % 12]->getBounds().getCentreX();
    const float bend = 36 + float((k * 17) % 41);
    const float decay = seconds >= .42f ? 0.f : std::exp(-12.f * seconds);
    const float dx = swingX * decay * std::cos(24.f * seconds);
    const float dy = 24.f * decay * std::sin(33.f * seconds);
    flex(p,x,75,y,156,75+bend*.7f+dy,dx*.6f);
  }
  void settle(float seconds) {
    if (swinging < 0) return;
    shapeLead(swinging, seconds);
    contact = std::max(0.f, 1.f - seconds / .19f);
    jacks[endJack(swinging, seatedSource)]->repaint();
    if (seconds >= .42f) {
      swinging = -1;
      stopTimer();
    }
    repaint(0, 65, getWidth(), 110);
  }
  void timerCallback() override {
    settle(float((Time::getMillisecondCounterHiRes() - seatedAt) * .001));
  }
  void seat(int id, float offset, bool upper = false) {
    settle(.42f);
    swinging = id;
    seatedSource = upper;
    swingX = std::clamp(offset, -115.f, 115.f);
    seatedAt = Time::getMillisecondCounterHiRes();
    settle(0);
    startTimerHz(60);
  }
  int cableAt(int jack, bool upper = false) const {
    // A shared socket can move only the selected cable. Never guess when
    // the active route does not pass through that socket.
    int selected = upper ? jack * 12 + target : source * 12 + jack;
    if (values[selected] != 0) return selected;
    int found = -1;
    for (int k = 0; k < 72; ++k)
      if ((upper ? k / 12 : k % 12) == jack && values[k] != 0) {
        if (found >= 0) return -1;
        found = k;
      }
    return found;
  }
  void drop(int socketIndex) {
    int origin = lifted;
    int srcIndex = dragSource;
    bool upper = liftingSource;
    liftingSource = false;
    lifted = dragSource = -1;
    hoverCable = -1;
    if (socketIndex < 0 || socketIndex >= (upper ? 6 : 12) ||
        srcIndex < 0 || (upper && origin < 0)) { repaint(); return; }
    int next = upper ? socketIndex * 12 + origin % 12 : srcIndex * 12 + socketIndex;
    if (origin < 0) {
      source = srcIndex;
      connect(socketIndex);
    } else if (values[origin] != 0 && values[next] == 0 && editing < 0 &&
               (!read || (read(origin) == values[origin] && read(next) == 0))) {
      float depth = values[origin];
      remember(next, 0, depth);
      past.back().previous = origin;
      moveLead(origin, next, depth);
    }
    repaint();
  }
  void moveLead(int from, int to, float depth) {
    source = from / 12;
    target = from % 12;
    change(0, false);
    source = to / 12;
    target = to % 12;
    change(depth, false);
    const bool upper = from / 12 != source;
    seat(to, float(jacks[endJack(from,upper)]->getBounds().getCentreX() -
                   jacks[endJack(to,upper)]->getBounds().getCentreX()), upper);
  }
  Slider amount;
  TextButton remove{"Disconnect"}, invert{"Invert"};
  String routeHelp(int id) const {
    if (!isPositiveAndBelow(id, 72)) return {};
    const int from = id / 12, to = id % 12;
    const char* motion[] = {
      "Main rate sets the pulse speed.", "Aux rate sets an independent rhythm.",
      "The filter envelope shapes each sweep.", "The volume envelope shapes the movement.",
      "Raise the mod wheel to hear the change.", "Bend upward to hear the change. Bending down reverses it."};
    const char* up[] = {
      "raises this oscillator's pitch", "widens the pulse on Pulse waves", "adds mixer grit",
      "raises cutoff for a brighter low-pass sound", "raises the first cutoff relative to the second",
      "emphasizes the first filter peak", "emphasizes the second filter peak",
      "brings out the echoes", "makes echoes last longer"};
    const char* down[] = {
      "lowers this oscillator's pitch", "narrows the pulse on Pulse waves", "cleans up the mixer",
      "lowers cutoff for a darker low-pass sound", "lowers the first cutoff relative to the second",
      "softens the first filter peak", "softens the second filter peak",
      "fades the echoes", "shortens the echo tail"};
    const int index = jmax(0, to - 3);
    const float v = values[id];
    const String header = src[from] + " → " + dst[to];
    if (!v) return header + "\n" + motion[from] + " A rising signal " + up[index]
        + " at positive depth and " + down[index] + " at negative depth.";
    return header + "  " + (v > 0 ? "+" : "") + String(v * 100, 1) + "%\n"
        + motion[from] + " A rising signal " + (v > 0 ? up[index] : down[index])
        + ". Drag the cable vertically to adjust depth. Zero disconnects.";
  }
  String jackHelp(int index, bool output, int pendingSource = -1) const {
    const int existing = cableAt(index, output);
    if (!output && pendingSource >= 0) return routeHelp(pendingSource * 12 + index);
    if (existing >= 0) return routeHelp(existing);
    if (!output) return routeHelp(source * 12 + index);
    const char* tips[] = {"Repeat a sweep or pulse at Main rate. Try Cutoff for a pulsing chord.",
      "Add a second rhythm. Try a slow sweep of Spacing for stereo movement.",
      "Shape a target with the filter attack, decay, sustain and release.",
      "Make another control follow the volume envelope of each note.",
      "Move a control by hand as you play. Try Delay mix for echoes on demand.",
      "Move another control while bending pitch. Try Drive for grit on bends."};
    return src[index] + " - " + tips[index] + " Select a destination to patch.";
  }
  String getTooltip() override { return routeHelp(hitCable(getMouseXYRelative().toFloat())); }
  struct Jack final : Button {
    PatchPanel &panel;
    int index;
    bool output;
    String getTooltip() override { return panel.jackHelp(index, output) + " " + Button::getTooltip(); }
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
    bool cancelled = false;
    int upperCable = -1;
    void mouseDown(const MouseEvent &event) override {
      cancelled = false;
      upperCable = output ? panel.cableAt(index, true) : -1;
      Button::mouseDown(event);
    }
    void mouseDrag(const MouseEvent &event) override {
      Button::mouseDrag(event);
      if (!cancelled && event.getDistanceFromDragStart() > 4 && panel.editing < 0) {
        if (panel.dragSource < 0) {
          panel.lifted = output ? -1 : panel.cableAt(index);
          if (!output && panel.lifted < 0) { cancelled = true; return; }
          panel.dragSource = output ? index : panel.lifted / 12;
        }
        panel.pointer = event.getEventRelativeTo(&panel).position;
        if (output) {
          // Drag across the top to repatch. Pull down to add a parallel send.
          panel.liftingSource = upperCable >= 0 && panel.pointer.y < 115.f;
          panel.lifted = panel.liftingSource ? upperCable : -1;
        }
        panel.repaint();
      }
    }
    void mouseUp(const MouseEvent &event) override {
      if (panel.dragSource < 0 && !cancelled) {
        Button::mouseUp(event);
        return;
      }
      // A release inside the original socket must not fire a click as well.
      auto click = std::move(onClick);
      onClick = nullptr;
      Button::mouseUp(event);
      onClick = std::move(click);
      auto pt = event.getEventRelativeTo(&panel).getPosition();
      int dest = -1;
      if (output && panel.dragSource >= 0) {
        panel.liftingSource = pt.y < 115;
        panel.lifted = panel.liftingSource ? upperCable : -1;
      }
      for (int j = 0; j < (panel.liftingSource ? 6 : 12); ++j)
        if (panel.jacks[(panel.liftingSource ? 0 : 6) + j]->getBounds().contains(pt)) dest = j;
      panel.drop(dest);
    }
    void paintButton(Graphics &g, bool hover, bool down) override {
      int highlight = panel.highlighted();
      bool selected = index == (output ? highlight / 12 : highlight % 12);
      if (output == panel.liftingSource && panel.dragSource >= 0)
        selected = getBounds().contains(panel.pointer.toInt());
      Colour c =
          panel.colors[output ? index
                              : (panel.dragSource >= 0 ? panel.dragSource
                                                       : highlight / 12)];
      float x = getWidth() * .5f, y = output ? 38.f : 35.f;
      bool connected = false;
      for (int k = 0; k < 72; k++)
        if (panel.values[k] != 0 && k != panel.lifted && index == (output ? k / 12 : k % 12)) {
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
      g.setImageResamplingQuality(Graphics::highResamplingQuality);
      g.setOpacity(1.f);
      g.drawImage(panel.socket, disc(16.5f));
      if (panel.swinging >= 0 && endJack(panel.swinging, panel.seatedSource) ==
          (output ? index : 6 + index) && panel.contact > 0) {
        g.setColour(ink.withAlpha(.85f * panel.contact));
        g.drawEllipse(disc(24.f - 7.f * panel.contact), 2);
      }
      bool fixedEnd = panel.dragSource >= 0 && (panel.liftingSource
                          ? !output && panel.lifted >= 0 && panel.lifted % 12 == index
                          : output && panel.dragSource == index);
      if (connected || fixedEnd) {
        Graphics::ScopedSaveState save(g);
        g.addTransform(
            AffineTransform::scale(1, output ? 1.f : -1.f).translated(x, y));
        panel.plug(g, c);
      }
      g.setColour(output && (selected || hover) ? c.brighter(.35f) : ink);
      g.setFont(FontOptions(13, Font::bold));
      g.drawFittedText(getName(), 0, output ? 0 : 56, getWidth(), 18,
                       Justification::centred, 1);
    }
  };
  // The centreline also drives hit testing. Raised edges catch light from above left.
  static void lead(Graphics &g, Colour c, const Path &p, bool selected, float scale=1.f) {
    if (!selected) c=c.darker(.18f);
    auto layer=[&](float width, Colour shade, float dx, float dy) {
      g.setColour(shade);
      g.strokePath(p,PathStrokeType(width*scale,PathStrokeType::curved,PathStrokeType::rounded),
                   AffineTransform::translation(dx*scale,dy*scale));
    };
    layer(17,Colours::black.withAlpha(.10f),2,6);
    layer(13,Colours::black.withAlpha(.22f),2,5);
    layer(11,Colours::black.withAlpha(.48f),1,3);
    layer(10,c.darker(2.4f),0,0);
    layer(8.6f,c.darker(.75f),0,-.45f);
    layer(6.7f,c,-.45f,-1);
    layer(3.3f,c.brighter(selected?.85f:.44f),-1,-1.85f);
    layer(1.1f,Colours::white.withAlpha(selected?.55f:.27f),-1.2f,-2.2f);
    layer(.7f,c.brighter(.18f),1.2f,3.2f);
  }
  const Image plugs=ImageCache::getFromMemory(InstrumentArt::Plugs_png,InstrumentArt::Plugs_pngSize);
  // A single Blender atlas. Withdrawal follows distance, independent of frame rate.
  static int plugPose(float distance) {
    return std::clamp(roundToInt(distance / 5.f),0,7);
  }
  void plug(Graphics &g,Colour c,int pose=0) const {
    int i=int(std::find(colors.begin(),colors.end(),c)-colors.begin());
    if(i>=6) return;
    float lift=pose/7.f;
    g.setColour(Colours::black.withAlpha(.3f-.14f*lift));
    g.fillRoundedRectangle(-9+lift*3,-4+lift*4,24,36,10);
    g.setColour(Colours::black.withAlpha(.56f-.35f*lift));
    g.fillRoundedRectangle(-9+lift*3,-5+lift*4,21,32,9);
    g.setOpacity(1.f);
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(plugs,-16,-27,32,64,128*i,256*pose,128,256);
  }
  bool colourRail = false;
  const Image socket = ImageCache::getFromMemory(InstrumentArt::Socket_png,
                                                  InstrumentArt::Socket_pngSize);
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
    for (int j = 0; j < 6; ++j)
      jacks[j]->setTooltip("Drag across to change the source, or down to add a cable. Select a shared cable first.");
    for (int j = 0; j < 12; ++j)
      jacks[6 + j]->setTooltip("Drag the connected plug to move it. For multiple cables, select the source first.");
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
    liftingSource = false;
    lifted = dragSource = -1;
    settle(.42f);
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
    if (e.previous >= 0) {
      int old = forward ? e.previous : e.id, next = forward ? e.id : e.previous;
      if (values[next] != 0 || std::abs(values[old] - e.after) > .00001f) {
        clearHistory();
        return;
      }
      from.pop_back();
      to.push_back(e);
      moveLead(old, next, e.after);
      return;
    }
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
    if (values[slot()] == 0) {
      change(.25f);
      seat(slot(), .16f * (jacks[source]->getX() - jacks[6 + target]->getX()));
    }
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
    amount.setTooltip(routeHelp(slot()));
    remove.setEnabled(v != 0);
    invert.setEnabled(v != 0);
    repaint();
  }
  void refresh(bool force = false) {
    if (!read || (!force && !isVisible()))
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
    settle(.42f);
    for (int k = 0; k < 72; ++k)
      shapeLead(k, .42f);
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
        AffineTransform::scale(1, liftingSource ? 1.f : -1.f).translated(pointer.x, pointer.y));
    int pose=7;
    for(int i=liftingSource?0:6;i<(liftingSource?6:18);++i) {
      auto box=jacks[i]->getBounds();
      Point<float> centre(float(box.getCentreX()),float(box.getY()+(liftingSource?38:35)));
      pose=std::min(pose,plugPose(pointer.getDistanceFrom(centre)));
    }
    plug(g, colors[dragSource], pose);
  }
  void paint(Graphics &g) override {
    g.setGradientFill(ColourGradient(Colour(0xff353b43), 0, 0,
                                     Colour(0xff1b1f25), 0, 238, false));
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 9);
    g.setColour(Colours::white.withAlpha(.15f));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 9, 1);
    // A contrasting rail separates the destination row from the sources.
    g.setGradientFill(ColourGradient(Colour(0xff944724), 0, 160,
                                     Colour(0xff69301b), getWidth(), 232, false));
    if (colourRail)
      g.fillRect(1, 162, getWidth() - 2, 71);
    g.setColour(Colour(0xff0f1115));
    g.drawHorizontalLine(233, 10, getWidth() - 10);
    g.setColour(Colour(0xff40444a));
    g.drawHorizontalLine(234, 10, getWidth() - 10);
    for (int pass = 0; pass < 2; ++pass)
      for (int k = 0; k < 72; ++k)
        if (k != lifted && values[k] != 0 && int(k == highlighted()) == pass)
          lead(g, colors[k/12], paths[k], pass);
    for (int k = 0; k < 72; ++k)
      if (k != lifted && values[k] < 0) {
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
      float lag = lifted < 0 ? 0.f : std::clamp(
          jacks[endJack(lifted,liftingSource)]->getBounds().getCentreX() - pointer.x, -115.f, 115.f);
      if (liftingSource && lifted >= 0) {
        float y = jacks[6 + lifted % 12]->getBounds().getCentreX();
        flex(line,pointer.x,pointer.y+34,y,156,(pointer.y+190)*.5f,lag*.32f);
      } else {
        float x = jacks[dragSource]->getBounds().getCentreX();
        flex(line,x,75,pointer.x,pointer.y-34,(pointer.y+41)*.5f,lag*.32f);
      }
      lead(g, colors[dragSource], line, true);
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
