#pragma once
// Patch cables across the top panel: what is plugged in, what fits where, and
// every way of moving a plug. Included in the instrument namespace.
//
// A node is one physical socket. Outputs come first, then inputs, then mults,
// so node - outCount is the host choice that stores a cable's far end.
struct PanelCable {
  int from = -1, to = -1; // Nodes. The signal runs from one to the other.
  int menu = -1;          // Set for attenuator menus: row * 3 + field.
  bool operator==(const PanelCable &o) const { return from == o.from && to == o.to && menu == o.menu; }
  int other(int n) const { return n == from ? to : from; }
};
struct PanelCables final : Component {
  using Cable = PanelCable;
  static constexpr int nodeCount = outCount + plugCount;
  static bool isOut(int n) { return n < outCount; }
  static bool isMult(int n) { return n >= outCount + inCount; }
  static bool isIn(int n) { return !isOut(n) && !isMult(n); }
  static int group(int n) { return (n - outCount - inCount) / 4; }
  static const Socket &socket(int n) {
    return isOut(n) ? static_cast<const Socket &>(outSockets[n])
         : isIn(n)  ? static_cast<const Socket &>(inSockets[n - outCount])
                    : multSockets[n - outCount - inCount];
  }
  static Point<float> place(int n) { return Panel::at(float(socket(n).x), float(socket(n).y)); }
  static int choiceFor(int n) { return isOut(n) ? n + 1 : n - outCount - inCount + outCount + 1; }
  static int nodeFor(int choice) { return choice <= outCount ? choice - 1 : choice - 1 + inCount; }
  static int outWith(int source) {
    if (source == ControlVoltage::auxLfo) source = ControlVoltage::auxTriangle;
    for (int i = 0; i < outCount; ++i)
      if (outSockets[i].source == source) return i;
    return -1;
  }
  static int inFor(Feeds feeds, int index) {
    for (int i = 0; i < inCount; ++i)
      if (inSockets[i].feeds == feeds && inSockets[i].index == index) return outCount + i;
    return -1;
  }

  struct Hint { String title, text; };
  enum View { full, faint, hidden };

  State &state;
  std::vector<Cable> cables;
  std::vector<Path> paths;
  Patch patch;
  View view = full;
  bool turning = false;                         // A knob is in the hand.
  std::function<bool(Point<float>)> controlAt;  // Knobs win over cable jackets.
  std::function<String(int)> advice;            // What else a socket needs to be heard.
  std::function<void(String)> announce;
  std::function<void()> changed;

  int fixed = -1, snap = -1;  // The seated end in hand, and the socket it would reach.
  Cable moving;               // The cable being moved, if it was already plugged in.
  Point<float> tip, downAt;
  bool dragging = false, travelled = false, swallow = false;
  int hoverNode = -1, hoverCable = -1, selected = -1, downNode = -1, downCable = -1;
  int swinging = -1;
  double swungAt = 0;

  // Sockets stay reachable without a mouse. The mouse talks to the layer.
  struct Port final : Button {
    PanelCables &layer;
    int node;
    Port(PanelCables &l, int n) : Button(socket(n).title), layer(l), node(n) {
      setInterceptsMouseClicks(false, false);
      setWantsKeyboardFocus(true);
      setTitle(socket(n).title);
      onClick = [this] { layer.showMenu(node); };
    }
    String getTooltip() override { return layer.describe(node).text; }
    void paintButton(Graphics &g, bool, bool) override {
      if (hasKeyboardFocus(true)) Panel::ring(g, getLocalBounds().toFloat().getCentre(), 30, Colour(0xffffb03a), 4);
    }
  };
  OwnedArray<Port> ports;

  explicit PanelCables(State &s) : state(s) {
    setWantsKeyboardFocus(false);
    for (int n = 0; n < nodeCount; ++n) {
      auto *p = ports.add(new Port(*this, n));
      addAndMakeVisible(p);
      p->setBounds(Rectangle<float>(64, 64).withCentre(place(n)).toNearestInt());
    }
    refresh();
  }

  float raw(const String &id) const { return state.getRawParameterValue(id)->load(); }
  void set(const String &id, float v) {
    auto *p = state.getParameter(id);
    if (raw(id) == v) return;
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(v));
    p->endChangeGesture();
  }

  // --- What is plugged in -------------------------------------------------
  int menuSource(int row, int field) const {
    const int i = row * 2 + field;
    if (int link = int(raw(linkId(i)))) return linkSource(link);
    if (int tap = int(raw(returnId(i)))) return ControlVoltage::mixerReturn + tap - 1;
    return int(raw(cvId(2 + 4 * row + field)));
  }
  std::vector<Cable> collect() const {
    std::vector<Cable> list;
    for (int i = 0; i < plugCount; ++i)
      if (int v = int(raw(plugId(i)))) list.push_back({nodeFor(v), outCount + i});
    // Attenuator menus on the settings page make the same connections.
    for (int row = 0; row < 3; ++row) {
      for (int field = 0; field < 2; ++field) {
        const int to = inFor(field ? Feeds::attenuatorControl : Feeds::attenuator, row);
        if (raw(plugId(to - outCount)) > 0) continue;
        const int source = menuSource(row, field), from = source ? outWith(source) : -1;
        if (from >= 0) list.push_back({from, to, row * 3 + field});
      }
      if (int target = int(raw(cvId(4 + 4 * row)))) {
        const int to = inFor(Feeds::control, target);
        if (to >= 0 && raw(plugId(to - outCount)) == 0)
          list.push_back({outWith(ControlVoltage::rowOut1 + row), to, row * 3 + 2});
      }
    }
    return list;
  }
  bool refresh() {
    auto next = collect();
    if (next == cables) return false;
    for (int i = 0; i < plugCount; ++i) patch.plugs[i] = int(raw(plugId(i)));
    cables = std::move(next);
    // Undo, a program or automation can take a cable out of the hand that
    // holds it. Every index points into the list that has just been replaced.
    hoverCable = selected = downCable = downNode = swinging = -1;
    if (moving.from >= 0 && std::find(cables.begin(), cables.end(), moving) == cables.end()) release();
    route();
    repaint();
    if (changed) changed();
    return true;
  }
  int count() const { return int(cables.size()); }
  bool occupied(int n) const { return cableAt(n) >= 0; }
  int cableAt(int n) const {
    for (int i = count(); --i >= 0;)
      if (cables[i].from == n || cables[i].to == n) return i;
    return -1;
  }
  // The output a node carries. Mults pass on whatever feeds them.
  int driver(int n) const {
    if (isOut(n)) return n;
    if (isMult(n)) return patch.driver(group(n)) - 1;
    return -1;
  }
  Signal kind(int n, int depth = 0) const {
    const int out = driver(n);
    if (out < 0) return Signal::movement;
    // An attenuator hands on the kind of signal it is given.
    for (int row = 0; row < 3 && depth < 3; ++row)
      if (outSockets[out].source == ControlVoltage::rowOut1 + row)
        for (auto &c : cables)
          if (c.to == inFor(Feeds::attenuator, row)) return kind(c.from, depth + 1);
    return outSockets[out].kind;
  }
  bool live(const Cable &c) const { return driver(c.from) >= 0; }

  // --- What fits where ----------------------------------------------------
  // A cable in the hand counts as unplugged, so it never blocks its own move.
  bool taken(int n) const {
    for (auto &c : cables)
      if (!(c == moving) && (c.from == n || c.to == n)) return true;
    return false;
  }
  bool driven(int n) const {
    if (isOut(n)) return true;
    auto rest = patch;
    if (moving.to >= 0) rest.plugs[moving.to - outCount] = 0;
    return isMult(n) && rest.driver(group(n)) > 0;
  }
  // 0 cannot connect, 1 works, 2 is a natural partner.
  int fit(int a, int b) const {
    if (a < 0 || b < 0 || a == b) return 0;
    if ((isOut(a) && isOut(b)) || (isIn(a) && isIn(b))) return 0;
    // A mult socket holds one plug, whichever end of the cable it is.
    if ((isMult(a) && taken(a)) || (isMult(b) && taken(b))) return 0;
    if (isMult(a) && isMult(b)) return group(a) == group(b) || (driven(a) && driven(b)) ? 0 : 1;
    if (isIn(a) || (isMult(a) && isOut(b))) std::swap(a, b);
    if (isMult(b)) return driven(b) ? 0 : 1; // An output into a mult.
    if (isMult(a) && !driven(a)) return 1;
    return inSockets[b - outCount].suits & suit(kind(a)) ? 2 : 1;
  }
  void clearMenu(int menu) {
    const int row = menu / 3, field = menu % 3;
    set(cvId(2 + 4 * row + field), 0);
    if (field < 2) {
      set(returnId(row * 2 + field), 0);
      set(linkId(row * 2 + field), 0);
    }
  }
  void unplug(const Cable &c) {
    if (c.menu >= 0) clearMenu(c.menu);
    else if (c.to >= 0) set(plugId(c.to - outCount), 0);
  }
  void unplug(int index) {
    if (!isPositiveAndBelow(index, count())) return;
    unplug(cables[index]);
    refresh();
  }
  void unplugAll() {
    for (auto &c : std::vector<Cable>(cables)) unplug(c);
    refresh();
  }
  // Joins two sockets, in either order. An input holds one cable, so a new one
  // takes the old one's place.
  bool join(int a, int b) {
    if (!fit(a, b)) return false;
    if (isIn(a) || (isMult(a) && isOut(b))) std::swap(a, b);
    for (auto &c : std::vector<Cable>(cables))
      if (c.to == b && c.menu >= 0) clearMenu(c.menu);
    set(plugId(b - outCount), float(choiceFor(a)));
    refresh();
    for (int i = 0; i < count(); ++i)
      if (cables[i].from == a && cables[i].to == b) swing(i);
    return true;
  }

  // --- Words --------------------------------------------------------------
  static String sentence(String s) { return s.substring(0, 1).toUpperCase() + s.substring(1); }
  String carries(int n) const {
    const int out = driver(n);
    return out >= 0 ? String(outSockets[out].phrase) : String("whatever you feed this mult");
  }
  String effect(int a, int b) const {
    if (isIn(a) || (isMult(a) && isOut(b))) std::swap(a, b);
    if (isMult(b)) return sentence(carries(a)) + " is copied to the other sockets in this group.";
    const auto &in = inSockets[b - outCount];
    auto text = sentence(carries(a)) + " " + in.phrase + ".";
    if (in.feeds == Feeds::attenuator)
      text = sentence(carries(a)) + " goes in here. The knob above sets how much comes out of OUTPUT.";
    if (advice) text << " " << advice(b);
    return text.trimEnd();
  }
  Hint describe(int n) const {
    const auto &s = socket(n);
    if (isMult(n))
      return {s.title, "Four joined sockets. Plug one cable in and take up to three copies out."};
    if (isOut(n))
      return {s.title, "Sends out " + String(s.phrase) + ". Drag a cable from here to any glowing socket."};
    const auto &in = inSockets[n - outCount];
    String text = "Whatever you plug in here " + String(in.phrase) + ".";
    if (advice) text << " " << advice(n);
    return {s.title, text.trimEnd()};
  }
  Hint describe(const Cable &c) const {
    return {String(socket(c.from).title) + String::fromUTF8("  \xe2\x86\x92  ") + socket(c.to).title,
            effect(c.from, c.to) + " Drag a plug to move it. Double-click to unplug."};
  }
  Hint hint() const {
    if (fixed >= 0) {
      if (snap >= 0 && snap != (moving.from >= 0 ? moving.other(fixed) : -1)) {
        String text = effect(fixed, snap);
        if (isIn(snap) && occupied(snap)) text << " Replaces the cable that is there.";
        return {String("Let go: ") + socket(snap).title, text};
      }
      return {String("From ") + socket(fixed).title,
              String("Bright rings are the best places for this cable. Dim rings also work. ") +
                  (moving.from >= 0 ? "Drop it in open space to unplug." : "Press Esc to put it away.")};
    }
    if (hoverCable >= 0 && hoverCable < count()) return describe(cables[hoverCable]);
    if (hoverNode >= 0) return describe(hoverNode);
    if (selected >= 0 && selected < count()) return describe(cables[selected]);
    return {};
  }

  // --- Shapes -------------------------------------------------------------
  static constexpr float plugSize = 124;
  static float lean(Point<float> at, Point<float> towards) {
    const float d = towards.x - at.x;
    return jlimit(-.42f, .42f, d / 1500.f + (d < 0 ? -.10f : .10f));
  }
  static Point<float> exitOf(Point<float> at, float angle) {
    return at + Point<float>(std::sin(angle), -std::cos(angle)) * (plugSize * .45f);
  }
  // The jacket leaves each plug along its axis, then hangs. Slack grows with
  // the span and differs per cable so neighbours stay apart.
  static Path hang(Point<float> a, Point<float> b, int variety, float sway) {
    const float la = lean(a, b), lb = lean(b, a);
    const auto p = exitOf(a, la), q = exitOf(b, lb);
    const float run = std::abs(q.x - p.x);
    if (run < 110) return loop(p, q, la, lb, sway);
    const float sag = 46 + run * .085f + float(variety * 29 % 53);
    const Point<float> mid((p.x + q.x) * .5f + sway,
                           std::max(p.y, q.y) * .55f + std::min(p.y, q.y) * .45f + sag);
    const float reach = 40 + run * .10f;
    auto up = [&](Point<float> from, float angle) {
      const auto c = from + Point<float>(std::sin(angle), -std::cos(angle)) * reach;
      return c.withY(std::max(c.y, -14.f));
    };
    const float pull = std::max(26.f, run * .26f) * (q.x < p.x ? -1.f : 1.f);
    const float tilt = (q.y - p.y) * .16f;
    Path path;
    path.startNewSubPath(p);
    path.cubicTo(up(p, la), mid - Point<float>(pull, tilt), mid);
    path.cubicTo(mid + Point<float>(pull, tilt), up(q, lb), q);
    return path;
  }
  // Sockets nearly above each other: the cable arches between neighbours, or
  // bows out to one side and comes down on the lower plug from above.
  static Path loop(Point<float> p, Point<float> q, float la, float lb, float sway) {
    if (p.y > q.y) { std::swap(p, q); std::swap(la, lb); }
    auto along = [](Point<float> from, float angle, float reach) {
      const auto c = from + Point<float>(std::sin(angle), -std::cos(angle)) * reach;
      return c.withY(std::max(c.y, -14.f));
    };
    const float drop = q.y - p.y;
    Path path;
    path.startNewSubPath(p);
    if (drop < 130) {
      path.cubicTo(along(p, la, 95).translated(sway, 0), along(q, lb, 95 + drop * .5f).translated(sway, 0), q);
      return path;
    }
    const float side = q.x < p.x ? -1.f : 1.f;
    const Point<float> mid((side < 0 ? std::min(p.x, q.x) : std::max(p.x, q.x)) + side * 52 + sway, p.y + drop * .42f);
    path.cubicTo(along(p, side * .5f, 80), {mid.x, mid.y - drop * .34f}, mid);
    path.cubicTo({mid.x, mid.y + drop * .26f}, along(q, side * .28f, drop * .30f), q);
    return path;
  }
  static int variety(const Cable &c) { return c.from * 7 + c.to * 3; }
  void route() {
    paths.clear();
    for (auto &c : cables) paths.push_back(hang(place(c.from), place(c.to), variety(c), 0));
  }
  void swing(int index) {
    swinging = index;
    swungAt = Time::getMillisecondCounterHiRes();
  }
  // Called by the panel's own clock.
  void animate() {
    if (swinging < 0) return;
    if (swinging >= count()) { swinging = -1; return; }
    const float t = float((Time::getMillisecondCounterHiRes() - swungAt) * .001);
    const auto &c = cables[swinging];
    paths[swinging] = hang(place(c.from), place(c.to), variety(c),
                           t < .7f ? 46 * std::exp(-5.f * t) * std::sin(17.f * t) : 0.f);
    if (t >= .7f) swinging = -1;
    repaint();
  }
  static Colour jacket(Signal kind) {
    switch (kind) {
    case Signal::sound: return Colour(0xffe6e3dc);
    case Signal::movement: return Colour(0xff3d86d8);
    case Signal::pulse: return Colour(0xffdf3d33);
    case Signal::pitch: return Colour(0xffefc22f);
    }
    return Colours::grey;
  }
  static int plugFrame(Signal kind) {
    return kind == Signal::sound ? 0 : kind == Signal::movement ? 4 : kind == Signal::pulse ? 2 : 3;
  }

  // --- Paint --------------------------------------------------------------
  static void drawPlug(Graphics &g, Point<float> at, float angle, int frame, bool lifted) {
    Graphics::ScopedSaveState save(g);
    if (lifted) at.y -= 10;
    g.addTransform(AffineTransform::rotation(angle, at.x, at.y));
    Panel::sprite(g, Panel::art().plug, frame, 6, 288, 288, at, plugSize, plugSize);
  }
  int focusCable() const { return hoverCable >= 0 ? hoverCable : selected; }
  void paint(Graphics &g) override {
    const bool holding = fixed >= 0;
    if (holding) paintTargets(g);
    else if (hoverNode >= 0 && hoverCable < 0) paintPartners(g);
    const int focus = holding ? -1 : focusCable();
    if (view != hidden || focus >= 0)
      for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < count(); ++i) {
          if ((i == focus) != (pass == 1)) continue;
          if (view == hidden && i != focus) continue;
          if (holding && cables[i] == moving) continue;
          float alpha = view == faint ? .38f : 1.f;
          if (holding || turning) alpha = std::min(alpha, .30f);
          // Pointing at a cable steps the others back, for as long as it lasts.
          if (focus >= 0 && hoverCable >= 0) alpha = i == focus ? 1.f : std::min(alpha, .4f);
          if (i == focus) alpha = 1;
          const auto c = live(cables[i]) ? jacket(kind(cables[i].from)) : Colour(0xff3c3c40);
          if (alpha < 1) g.beginTransparencyLayer(alpha);
          Panel::Jacket::shadow(g, paths[i]);
          Panel::Jacket::draw(g, paths[i], c);
          if (alpha < 1) g.endTransparencyLayer();
        }
    for (auto &c : cables) {
      if (holding && c == moving) continue;
      const int frame = live(c) ? plugFrame(kind(c.from)) : 1;
      for (int end : {c.from, c.to}) {
        if (focus >= 0 && cables[focus] == c) Panel::glow(g, place(end), 62, Colours::white.withAlpha(.8f));
        drawPlug(g, place(end), lean(place(end), place(c.other(end))), frame, false);
      }
    }
    if (holding) {
      const auto from = place(fixed), to = snap >= 0 ? place(snap) : tip;
      const bool sends = !isIn(fixed);
      const bool known = sends ? driver(fixed) >= 0 : snap >= 0 && driver(snap) >= 0;
      const auto k = sends ? kind(fixed) : snap >= 0 ? kind(snap) : Signal::sound;
      const auto p = hang(from, to, fixed * 7, 0);
      const int frame = known ? plugFrame(k) : sends ? 1 : 0;
      Panel::Jacket::shadow(g, p);
      Panel::Jacket::draw(g, p, known || !sends ? jacket(k) : Colour(0xff3c3c40));
      drawPlug(g, from, lean(from, to), frame, false);
      drawPlug(g, to, lean(to, from), frame, snap < 0);
    }
    paintNames(g);
  }
  // A socket's printed name, lifted above rings and cables so it can be read.
  static void paintName(Graphics &g, int n, Colour tag) {
    const String text = socket(n).label;
    if (text.isEmpty()) return;
    const auto font = Panel::legend(text.length() > 10 ? 19.f : 23.f);
    const auto r = Rectangle<float>(Panel::textWidth(font, text) + (text.length() > 10 ? 7.f : 12.f), 24).withCentre(place(n).translated(0, 35));
    g.setColour(Colours::black.withAlpha(.35f));
    g.fillRect(r.expanded(2));
    g.setColour(tag);
    g.fillRect(r);
    g.setColour(Colour(0xff141416));
    g.setFont(font);
    g.drawText(text, r.translated(0, 1).expanded(20, 0), Justification::centred, false);
  }
  // The full name of the socket under the pointer.
  void paintTag(Graphics &g, int n) const {
    const auto font = Panel::body(33);
    const float w = Panel::textWidth(font, socket(n).title) + 32;
    auto r = Rectangle<float>(w, 48).withCentre(place(n).translated(0, 82));
    r.setX(jlimit(12.f, getWidth() - w - 12, r.getX()));
    g.setColour(Colours::black.withAlpha(.12f));
    for (int i = 5; i > 0; --i) g.fillRoundedRectangle(r.expanded(float(i)).translated(-1, 3), 6);
    g.setColour(Colour(0xfff4f1ea));
    g.fillRoundedRectangle(r, 4);
    g.setColour(Colour(0xff141416));
    g.setFont(font);
    g.drawText(socket(n).title, r, Justification::centred, false);
  }
  static Colour best() { return Colour(0xffffe27a); }
  void paintNames(Graphics &g) const {
    const bool holding = fixed >= 0;
    const int hand = holding ? fixed : hoverNode;
    if (!holding && hoverCable >= 0)
      for (int end : {cables[hoverCable].from, cables[hoverCable].to}) paintName(g, end, Colours::white);
    if (hand < 0) return;
    for (int n = 0; n < nodeCount; ++n) {
      const int f = n == hand ? 0 : fit(hand, n);
      if (f == 2 && (holding || !occupied(n))) paintName(g, n, best());
      else if (f == 1 && holding) paintName(g, n, Colour(0xffd8d5ce));
    }
    if (holding && snap < 0) return;
    const int n = holding ? snap : hoverNode;
    paintName(g, n, Colours::white);
    paintTag(g, n);
  }
  // With a cable in hand, sockets say whether it fits.
  void paintTargets(Graphics &g) {
    for (int n = 0; n < nodeCount; ++n) {
      if (n == fixed) continue;
      const auto c = place(n);
      const int f = fit(fixed, n);
      if (f == 2) {
        Panel::glow(g, c, 46, best().withAlpha(.75f));
        Panel::ring(g, c, 25, Colours::black.withAlpha(.6f), 8);
        Panel::ring(g, c, 25, best(), 5);
      } else if (f == 1) {
        Panel::ring(g, c, 25, Colours::black.withAlpha(.5f), 5);
        Panel::ring(g, c, 25, Colours::white.withAlpha(.6f), 3);
      } else {
        g.setColour(Colours::black.withAlpha(.58f));
        g.fillEllipse(Rectangle<float>(46, 46).withCentre(c));
      }
    }
    if (snap >= 0) Panel::ring(g, place(snap), 31, Colours::white, 5);
  }
  void paintPartners(Graphics &g) {
    Panel::ring(g, place(hoverNode), 26, Colours::white, 5);
    for (int n = 0; n < nodeCount; ++n)
      if (fit(hoverNode, n) == 2 && !occupied(n)) {
        Panel::ring(g, place(n), 25, Colours::black.withAlpha(.45f), 7);
        Panel::ring(g, place(n), 25, best().withAlpha(.85f), 4);
      }
  }

  // --- Hands --------------------------------------------------------------
  int nodeAt(Point<float> p, float radius = 33) const {
    for (int n = 0; n < nodeCount; ++n)
      if (place(n).getDistanceFrom(p) < radius) return n;
    return -1;
  }
  // The plug under a point, as cable and seated node.
  std::pair<int, int> plugAt(Point<float> p) const {
    for (int i = count(); --i >= 0;)
      for (int end : {cables[i].to, cables[i].from}) {
        const auto at = place(end);
        const auto top = exitOf(at, lean(at, place(cables[i].other(end))));
        const auto nearest = Line<float>(at, top).findNearestPointTo(p);
        if (nearest.getDistanceFrom(p) < 19) return {i, end};
      }
    return {-1, -1};
  }
  int jacketAt(Point<float> p) const {
    if (view == hidden) return -1;
    int best = -1;
    float reach = 13;
    for (int i = 0; i < count(); ++i) {
      if (!paths[i].getBounds().expanded(reach).contains(p)) continue;
      Point<float> nearest;
      paths[i].getNearestPoint(p, nearest);
      if (const float d = nearest.getDistanceFrom(p); d < reach) { reach = d; best = i; }
    }
    return best;
  }
  bool hitTest(int x, int y) override {
    if (fixed >= 0) return true;
    const Point<float> p{float(x), float(y)};
    if (plugAt(p).first >= 0 || nodeAt(p) >= 0) return true;
    return (!controlAt || !controlAt(p)) && jacketAt(p) >= 0;
  }
  void hover(Point<float> p) {
    const auto plug = plugAt(p);
    const int node = plug.first >= 0 ? plug.second : nodeAt(p);
    const int cable = plug.first >= 0 ? plug.first : node >= 0 ? cableAt(node) : jacketAt(p);
    if (node == hoverNode && cable == hoverCable) return;
    hoverNode = node;
    hoverCable = cable;
    setMouseCursor(node >= 0 ? MouseCursor::DraggingHandCursor : MouseCursor::PointingHandCursor);
    repaint();
  }
  void hold(int node, Cable from = Cable()) {
    fixed = node;
    moving = from;
    selected = hoverCable = hoverNode = -1;
    setMouseCursor(MouseCursor::DraggingHandCursor);
  }
  void carry(Point<float> p) {
    tip = p;
    snap = -1;
    float reach = 58;
    for (int n = 0; n < nodeCount; ++n) {
      const bool home = moving.from >= 0 && n == moving.other(fixed);
      if (const float d = place(n).getDistanceFrom(p); d < reach && (home || fit(fixed, n))) {
        reach = d;
        snap = n;
      }
    }
    repaint();
  }
  void release() {
    fixed = snap = -1;
    moving = Cable();
    dragging = false;
    setMouseCursor(MouseCursor::NormalCursor);
    repaint();
  }
  void drop() {
    const int from = fixed, to = snap;
    const Cable old = moving;
    const bool home = old.from >= 0 && to == old.other(from);
    if (!home && old.from >= 0) unplug(old);
    if (to >= 0 && !home) {
      // The old cable is out, so its own socket no longer blocks the new one.
      if (old.from >= 0) refresh();
      moving = Cable();
      join(from, to);
    }
    release();
    refresh();
  }
  void mouseMove(const MouseEvent &e) override {
    if (fixed >= 0) carry(e.position);
    else hover(e.position);
  }
  void mouseExit(const MouseEvent &) override {
    if (hoverNode < 0 && hoverCable < 0) return;
    hoverNode = hoverCable = -1;
    repaint();
  }
  void mouseDown(const MouseEvent &e) override {
    travelled = swallow = false;
    if (fixed >= 0) { // Second click of click-to-connect.
      swallow = true;
      if (e.mods.isPopupMenu()) { release(); return; }
      carry(e.position);
      drop();
      return;
    }
    downAt = e.position;
    const auto plug = plugAt(downAt);
    downCable = plug.first;
    downNode = plug.first >= 0 ? plug.second : nodeAt(downAt);
    if (downCable < 0 && downNode < 0) {
      downCable = jacketAt(downAt);
      if (downCable >= 0) { // A jacket gives up its nearer plug.
        auto &c = cables[downCable];
        downNode = place(c.from).getDistanceFrom(downAt) < place(c.to).getDistanceFrom(downAt) ? c.from : c.to;
      }
    } else if (downCable < 0)
      downCable = cableAt(downNode);
    if (e.mods.isPopupMenu()) {
      swallow = true;
      showMenu(downNode, downCable);
    }
  }
  void mouseDrag(const MouseEvent &e) override {
    if (swallow || downNode < 0) return;
    if (!travelled && e.position.getDistanceFrom(downAt) > 12) {
      travelled = dragging = true;
      const bool copy = e.mods.isAltDown() && isOut(downNode);
      if (downCable >= 0 && !copy) hold(cables[downCable].other(downNode), cables[downCable]);
      else hold(downNode);
    }
    if (dragging) carry(e.position);
  }
  void mouseUp(const MouseEvent &e) override {
    if (swallow) return;
    if (dragging) { carry(e.position); drop(); return; }
    if (downCable >= 0) {
      selected = selected == downCable ? -1 : downCable;
      repaint();
    } else if (downNode >= 0) { // Click here, then click there.
      hold(downNode);
      carry(e.position);
      snap = -1;
    }
  }
  void mouseDoubleClick(const MouseEvent &e) override {
    if (fixed >= 0) return;
    const auto plug = plugAt(e.position);
    unplug(plug.first >= 0 ? plug.first : nodeAt(e.position) < 0 ? jacketAt(e.position) : -1);
  }
  bool key(const KeyPress &k) {
    if (k == KeyPress::escapeKey && (fixed >= 0 || selected >= 0)) {
      selected = -1;
      release();
      return true;
    }
    if ((k == KeyPress::deleteKey || k == KeyPress::backspaceKey) && selected >= 0) {
      unplug(selected);
      return true;
    }
    return false;
  }
  // Everything the mouse can do, as a menu.
  void showMenu(int node, int cable = -1) {
    PopupMenu m;
    m.setLookAndFeel(&getLookAndFeel());
    std::vector<std::function<void()>> actions;
    auto add = [&](PopupMenu &to, String text, std::function<void()> f) {
      actions.push_back(std::move(f));
      to.addItem(int(actions.size()), text);
    };
    for (int i = 0; i < count(); ++i) {
      const auto c = cables[i];
      if (i == cable || (node >= 0 && (c.from == node || c.to == node)))
        add(m, String("Unplug ") + socket(c.from).title + String::fromUTF8(" \xe2\x86\x92 ") + socket(c.to).title,
            [this, c] {
              if (std::find(cables.begin(), cables.end(), c) != cables.end()) unplug(c);
              refresh();
            });
    }
    bool room = false;
    for (int n = 0; n < nodeCount && !room; ++n) room = fit(node, n) > 0;
    if (room) {
      m.addSectionHeader(isIn(node) ? "Connect from" : "Connect to");
      PopupMenu others;
      for (int n = 0; n < nodeCount; ++n)
        if (const int f = fit(node, n)) {
          auto text = String(socket(n).title);
          if (!isMult(n)) text << String::fromUTF8("  \xe2\x80\x93  ") << socket(n).phrase;
          add(f == 2 ? m : others, text, [this, node, n] { join(node, n); });
        }
      m.addSubMenu("Other sockets that work", others);
    }
    if (actions.empty()) return;
    auto options = PopupMenu::Options().withParentComponent(nullptr);
    if (node >= 0) options = options.withTargetComponent(ports[node]);
    m.showMenuAsync(options, [safe = SafePointer<PanelCables>(this), actions](int id) {
      if (safe && id > 0) actions[size_t(id - 1)]();
    });
  }
};
