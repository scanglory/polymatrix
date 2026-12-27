#pragma once
// The playing surface: a Matriarch-style front panel drawn in panel units and
// shown at any size. Every control edits an existing host parameter, so the
// settings pages, automation and saved sounds always agree with it.
struct InstrumentPanel final : Component, private AsyncUpdater, private AudioProcessorListener {
  using Knob = Panel::Knob;
  using Lamp = Panel::Lamp;
  Panel::SharedArt pictures;
  Instrument &s;
  ArpPanel &arp;
  FlowPanel &flow;
  SoundPanel &sound;
  PanelCables cables;

  enum Section { arpeggio, modulation, utilityA, oscillators, mixer, filters, utilityB, envelopes, delay, output, sections };
  struct Box { int left, right; Colour tint; };
  static constexpr int top = 60, bottom = 858;
  // The steel cheeks end here, just outside the first and last plates.
  static constexpr float cheek = 84;
  const std::array<Box, sections> boxes{{{39, 329, Panel::yellow}, {343, 679, Panel::black}, {693, 861, Panel::black},
      {875, 1545, Panel::blue}, {1559, 1879, Panel::black}, {1893, 2349, Panel::green}, {2364, 2532, Panel::black},
      {2546, 3201, Panel::black}, {3215, 3535, Panel::purple}, {3549, 3717, Panel::black}}};

  bool coloured = true;
  bool tinted(int m) const { return coloured && boxes[m].tint != Panel::black; }
  Colour plateOf(int m) const { return tinted(m) ? boxes[m].tint : Panel::black; }
  Colour inkOf(int m) const { return tinted(m) ? Panel::black : Panel::white; }
  void finish(bool colour) {
    coloured = colour;
    plate.repaint();
  }

  // ---------------------------------------------------------------- Print --
  // The printed panel never moves, so it is drawn once per window size.
  struct Plate final : Component {
    InstrumentPanel &front;
    explicit Plate(InstrumentPanel &f) : front(f) {
      setInterceptsMouseClicks(false, false);
      setBufferedToImage(true);
      setOpaque(true);
    }
    void paint(Graphics &g) override { front.print(g); }
  } plate{*this};

  enum Style { plain, boxed, outlined };
  static constexpr float titleSize = 31, nameSize = 29, jackSize = 21.5f, smallSize = 20;
  struct Ink {
    Graphics &g;
    Colour ink, plate;
    void text(String t, float x, float y, float size, Style style = plain, Colour box = {}) const {
      const auto font = Panel::legend(size);
      const auto c = Panel::at(x, y);
      const float w = Panel::textWidth(font, t);
      auto r = Rectangle<float>(w + size * .42f, size * .92f).withCentre(c);
      const Colour fill = box.isTransparent() ? ink : box;
      if (style == boxed) {
        g.setColour(fill);
        g.fillRect(r);
      } else if (style == outlined) {
        g.setColour(fill);
        g.drawRect(r, 2.2f);
      }
      g.setColour(style == boxed ? (box.isTransparent() ? plate : Panel::black) : style == outlined ? fill : ink);
      g.setFont(font);
      g.drawText(t, Rectangle<float>(w + 40, size * 1.4f).withCentre(c.translated(0, size * .045f)),
                 Justification::centred, false);
    }
    void line(float x1, float y1, float x2, float y2, float w = 2.4f) const {
      g.setColour(ink);
      g.drawLine({Panel::at(x1, y1), Panel::at(x2, y2)}, w);
    }
    void ticks(float x, float y, float inner = 48, float outer = 59) const {
      const auto c = Panel::at(x, y);
      g.setColour(ink);
      for (int i = 0; i <= 10; ++i) {
        const float a = degreesToRadians(-150.f + 30 * i);
        g.drawLine({c.getPointOnCircumference(inner, a), c.getPointOnCircumference(outer, a)}, 2.3f);
      }
    }
    // Minus, zero and plus over a knob that rests in the middle.
    void bipolar(float x, float y) const {
      const auto c = Panel::at(x, y);
      g.setColour(ink);
      for (float side : {-1.f, 1.f}) {
        Path arc;
        arc.addCentredArc(c.x, c.y, 69, 69, 0, side * .22f, side * 1.02f, true);
        g.strokePath(arc, PathStrokeType(2.2f));
        const auto tip = c.getPointOnCircumference(69, side * 1.12f), back = c.getPointOnCircumference(69, side * .99f);
        g.drawArrow({back, tip}, 0.1f, 9, 10);
      }
      text("0", x, y - 69, smallSize);
      text("-", x - 70, y - 33, nameSize);
      text("+", x + 70, y - 33, nameSize);
    }
    void knob(float x, float y, String name, bool centre = false, Style style = plain, Colour box = {}) const {
      Panel::sprite(g, Panel::art().knobShadow, 0, 1, 256, 256, Panel::at(x, y), 200, 200);
      ticks(x, y);
      if (centre) bipolar(x, y);
      text(name, x, y + 65, nameSize, style, box);
    }
    void wave(int shape, Point<float> c) const { waveform(g, shape, c, 1.f); }
  };
  enum Shape { sineShape, sawShape, rampShape, squareShape, stairShape, randomShape, triShape, pulseShape };
  static void waveform(Graphics &g, int shape, Point<float> c, float scale) {
    Path p;
    auto points = [&](std::initializer_list<Point<float>> list) {
      bool first = true;
      for (auto q : list) {
        if (first) p.startNewSubPath(c + q * scale);
        else p.lineTo(c + q * scale);
        first = false;
      }
    };
    switch (shape) {
    case sineShape:
      p.startNewSubPath(c + Point<float>(-9, 0) * scale);
      p.cubicTo(c + Point<float>(-6, -12) * scale, c + Point<float>(-3, -12) * scale, c);
      p.cubicTo(c + Point<float>(3, 12) * scale, c + Point<float>(6, 12) * scale, c + Point<float>(9, 0) * scale);
      break;
    case sawShape: points({{-8, 8}, {-8, -8}, {8, 8}}); break;
    case rampShape: points({{-8, 8}, {8, -8}, {8, 8}}); break;
    case squareShape: points({{-9, 8}, {-9, -8}, {0, -8}, {0, 8}, {9, 8}, {9, -8}}); break;
    case stairShape: points({{-10, 8}, {-10, 2}, {-5, 2}, {-5, -8}, {3, -8}, {3, 2}, {8, 2}, {8, 8}}); break;
    case randomShape:
      p.startNewSubPath(c + Point<float>(-12, 5) * scale);
      p.cubicTo(c + Point<float>(-9, -3) * scale, c + Point<float>(-7, -3) * scale, c + Point<float>(-5, 5) * scale);
      p.cubicTo(c + Point<float>(-3, 14) * scale, c + Point<float>(0, -18) * scale, c + Point<float>(3, -6) * scale);
      p.cubicTo(c + Point<float>(5, 4) * scale, c + Point<float>(8, 2) * scale, c + Point<float>(12, -4) * scale);
      break;
    case triShape: points({{-8, 8}, {0, -8}, {8, 8}}); break;
    case pulseShape: points({{-9, 8}, {-9, -8}, {-4, -8}, {-4, 8}, {9, 8}, {9, -8}}); break;
    }
    g.strokePath(p, PathStrokeType(2.6f * scale, PathStrokeType::mitered));
  }

  static void grain(Graphics &g, Rectangle<float> r, float amount) { Panel::grain(g, r, amount, 1); }
  static Point<float> legendAt(float x, float y, int frame, float r = 64) {
    return Panel::at(x, y).getPointOnCircumference(r, degreesToRadians(-75.f + 30.f * frame)) -
           Point<float>(Panel::dx, Panel::dy);
  }
  void socketPrint(const Ink &ink, Point<float> c, String text, bool out) const {
    Panel::sprite(ink.g, Panel::art().jack, 0, 1, 168, 168, c, 70, 70);
    ink.text(text, c.x - Panel::dx, c.y - Panel::dy + 33, text.length() > 10 ? 19.f : jackSize, out ? boxed : plain);
  }
  int sectionAt(float x) const {
    for (int m = 0; m < sections; ++m)
      if (x >= boxes[m].left && x <= boxes[m].right) return m;
    return output;
  }
  void print(Graphics &g) {
    const float w = Panel::width, h = Panel::height;
    g.fillAll(Colour(0xff111113));
    // Steel cheeks either side, panel between them.
    g.setGradientFill(ColourGradient(Colour(0xff2c2c2f), 0, 0, Colour(0xff161618), 0, h, false));
    g.fillRect(0.f, 0.f, w, h);
    grain(g, {0, 0, w, h}, .15f);
    const Rectangle<float> face(cheek, 0, w - 2 * cheek, 916);
    g.setColour(Panel::black);
    g.fillRect(face);
    grain(g, face, .13f);
    for (float x : {cheek, w - cheek}) {
      g.setGradientFill(ColourGradient(Colours::black.withAlpha(.75f), x, 0, Colours::black.withAlpha(0.f), x + (x < 200 ? -18.f : 18.f), 0, false));
      g.fillRect(x < 200 ? x - 18 : x, 0.f, 18.f, h);
      g.setColour(Colours::white.withAlpha(.09f));
      g.fillRect(x - 1, 0.f, 2.f, 990.f);
    }
    for (int m = 0; m < sections; ++m) {
      const auto r = Rectangle<float>::leftTopRightBottom(boxes[m].left + Panel::dx, top + Panel::dy,
                                                          boxes[m].right + Panel::dx, bottom + Panel::dy);
      if (tinted(m)) {
        g.setColour(plateOf(m));
        g.fillRect(r);
        grain(g, r, .06f);
      } else {
        g.setColour(Panel::white.withAlpha(.92f));
        g.drawRect(r, 3.2f);
      }
    }
    // Name strip, then the lip above the keys.
    const auto strip = Rectangle<float>::leftTopRightBottom(boxes[arpeggio].left + Panel::dx, 836, boxes[output].right + Panel::dx, 916);
    g.setColour(coloured ? Panel::blue : Panel::black);
    g.fillRect(strip);
    grain(g, strip, coloured ? .06f : .13f);
    if (!coloured) {
      g.setColour(Panel::white.withAlpha(.92f));
      g.drawRect(strip.withTrimmedBottom(6), 3.2f);
    }
    signature(g, strip);
    g.setGradientFill(ColourGradient(Colour(0xff39393c), 0, 916, Colour(0xff0b0b0c), 0, 990, false));
    g.fillRect(0.f, 916.f, w, 74.f);
    g.setColour(Colours::white.withAlpha(.16f));
    g.fillRect(0.f, 917.f, w, 2.f);
    g.setGradientFill(ColourGradient(Colour(0xff050506), 0, 1630, Colour(0xff2a2a2d), 0, h, false));
    g.fillRect(0.f, 1630.f, w, h - 1630);
    printModules(g);
    printHands(g);
  }
  void signature(Graphics &g, Rectangle<float> strip) {
    const Colour ink = coloured ? Panel::black : Panel::white;
    g.setColour(ink);
    auto outline = [&](const String &t, float size, float x, bool right) {
      GlyphArrangement glyphs;
      glyphs.addLineOfText(Font(FontOptions(Panel::art().michroma).withHeight(size)), t, 0, 0);
      Path p;
      glyphs.createPath(p);
      const auto b = p.getBounds();
      p.applyTransform(AffineTransform::translation(right ? x - b.getRight() : x - b.getX(), strip.getCentreY() - b.getCentreY()));
      g.strokePath(p, PathStrokeType(2.4f));
      return p.getBounds();
    };
    const auto name = outline("BENTRIARCH", 80, strip.getX() + 26, false);
    g.setFont(Font(FontOptions(Panel::art().michroma).withHeight(27)));
    g.drawText("SEMI-MODULAR", Rectangle<float>(name.getRight() + 18, strip.getCentreY() - 31, 520, 30), Justification::centredLeft);
    g.drawText("ANALOG SYNTHESIZER", Rectangle<float>(name.getRight() + 18, strip.getCentreY() + 1, 520, 30), Justification::centredLeft);
    outline("ben", 88, strip.getRight() - 30, true);
  }
  void printModules(Graphics &g) {
    std::vector<Ink> ink;
    for (int m = 0; m < sections; ++m) ink.push_back({g, inkOf(m), plateOf(m)});
    const char *titles[]{"ARP/SEQ", "MODULATION", "UTILITIES", "OSCILLATORS", "MIXER",
                         "FILTERS", "UTILITIES", "ENVELOPE GENERATORS", "STEREO DELAY", "OUTPUT"};
    for (int m = 0; m < sections; ++m)
      ink[m].text(titles[m], (boxes[m].left + boxes[m].right) * .5f, 83, titleSize);

    for (int n = 0; n < PanelCables::nodeCount; ++n) {
      if (PanelCables::isMult(n)) continue;
      const auto &k = PanelCables::socket(n);
      socketPrint(ink[sectionAt(float(k.x))], PanelCables::place(n), k.label, PanelCables::isOut(n));
    }
    for (int i = 0; i < 2; ++i) {
      const float x = i ? 2446.f : 775.f;
      const auto &u = ink[i ? utilityB : utilityA];
      u.g.setColour(u.ink);
      u.g.drawRect(Rectangle<float>(76, 76).withCentre(Panel::at(x, 165)), 2.4f);
      for (int j = 0; j < 4; ++j)
        Panel::sprite(g, Panel::art().jack, 0, 1, 168, 168,
                      PanelCables::place(outCount + inCount + i * 4 + j), 70, 70);
      u.text("MULT", x, 236, 26);
    }

    const auto &a = ink[arpeggio];
    a.knob(182, 325, "RATE / DIV");
    a.text("ARP", 60, 475, smallSize); a.text("SEQ", 102, 475, smallSize); a.text("REC", 145, 475, smallSize, boxed);
    a.text("MODE", 102, 497, 26);
    a.text("ORD", 56, 573, smallSize); a.text("FW/BW", 102, 573, smallSize); a.text("RND", 148, 573, smallSize);
    a.text("DIRECTION", 102, 595, 26);
    a.text("1", 76, 672, smallSize); a.text("2", 102, 672, smallSize); a.text("3", 128, 672, smallSize);
    a.text("OCT / BANK", 102, 694, 26);
    for (int i = 0; i < 4; ++i) {
      const auto p = legendAt(266, 537, 1 + i);
      a.text(String(i + 1), p.x, p.y, 23);
    }
    a.text("SEQUENCE", 266, 600, nameSize);
    a.text("REST", 97, 834, nameSize); a.text("TIE", 182, 834, nameSize); a.text("RATCHET", 267, 834, nameSize);

    const auto &m = ink[modulation];
    m.knob(509, 325, "RATE");
    const int shapesInOrder[]{sineShape, sawShape, rampShape, squareShape, stairShape, randomShape};
    for (int i = 0; i < 6; ++i) {
      const auto p = legendAt(426, 534, i, 66);
      g.setColour(m.ink);
      m.wave(shapesInOrder[i], Panel::at(p.x, p.y));
    }
    { const auto p = legendAt(426, 534, 6, 66); m.text("S/H", p.x, p.y, 19); }
    m.text("WAVEFORM", 426, 600, nameSize);
    m.knob(592, 534, "PITCH AMT", false, boxed, Panel::blue);
    m.line(552, 599, 509, 599); m.line(509, 599, 509, 618);
    m.text("1 & 3", 466, 672, smallSize); m.text("ALL", 509, 672, smallSize); m.text("2 & 4", 552, 672, smallSize);
    m.text("PITCH MOD ASSIGN", 509, 692, 24);
    m.knob(426, 770, "CUTOFF AMT", false, boxed, Panel::green);
    m.knob(592, 770, "PULSE WIDTH AMT", false, outlined, Panel::blue);

    ink[utilityA].knob(775, 325, "ATTENUATOR", true);
    ink[utilityA].knob(775, 633, "ATTENUATOR", true);
    ink[utilityB].knob(2446, 325, "ATTENUATOR", true);
    ink[utilityB].knob(2446, 633, "LFO RATE");

    const auto &o = ink[oscillators];
    for (int i = 0; i < 4; ++i) {
      const float x = 958 + 167.f * i;
      o.text(String(i + 1), x, 106, titleSize);
      if (i) {
        o.line(x - 84, 97, x - 84, 446);
        o.line(x - 84, 648, x - 84, 841);
        o.knob(x, 534, "FREQUENCY", true);
        o.text(String(i), x - 60, 633, 22);
        o.line(x - 50, 633, x - 24, 633);
        g.drawArrow({Panel::at(x - 40, 633), Panel::at(x - 53, 633)}, .1f, 9, 10);
        Path arc;
        const auto c = Panel::at(x, 633);
        arc.addCentredArc(c.x, c.y, 22, 22, 0, -2.2f, -.94f, true);
        g.strokePath(arc, PathStrokeType(2.2f));
      }
      const char *feet[]{"32'", "16'", "8'", "4'", "2'"};
      for (int j = 0; j < 5; ++j) {
        const auto p = legendAt(x, 324, j, 63);
        o.text(feet[j], p.x, p.y, 23);
      }
      o.text("OCTAVE", x, 390, nameSize);
      const int order[]{sineShape, triShape, sawShape, squareShape, pulseShape};
      for (int j = 0; j < 5; ++j) {
        const auto p = legendAt(x, 770, j, 64);
        const auto c = Panel::at(p.x, p.y);
        const bool solid = j > 2;
        g.setColour(o.ink);
        if (solid) {
          g.fillRect(Rectangle<float>(25, 24).withCentre(c));
          g.setColour(o.plate);
        }
        waveform(g, order[j], c, solid ? .82f : .92f);
      }
      o.text("WAVEFORM", x, 834, nameSize);
    }
    o.text("SYNC", 958, 599, nameSize);
    o.text("ENABLE", 958, 620, nameSize);
    well(g, 958, 534, 1);

    const auto &x = ink[mixer];
    x.knob(1718, 325, "NOISE");
    const int mx[]{1634, 1801, 1634, 1801}, my[]{534, 534, 770, 770};
    for (int i = 0; i < 4; ++i) x.knob(float(mx[i]), float(my[i]), "OSCILLATOR " + String(i + 1), false, boxed, Panel::blue);

    const auto &f = ink[filters];
    {
      const auto c = Panel::at(2119, 342);
      Panel::sprite(g, Panel::art().knobShadow, 0, 1, 256, 256, c, 274, 274);
      g.setColour(f.ink);
      for (int i = 0; i <= 50; ++i) {
        const bool major = i % 5 == 0;
        const float angle = degreesToRadians(-150.f + 6 * i);
        g.drawLine({c.getPointOnCircumference(major ? 70.f : 73.f, angle), c.getPointOnCircumference(83, angle)}, major ? 4.f : 2.f);
      }
      f.text("20Hz", 2057, 422, 22); f.text("200Hz", 2027, 285, 22);
      f.text("2kHz", 2207, 285, 22); f.text("20kHz", 2186, 422, 22);
      f.text("CUTOFF", 2119, 438, nameSize);
    }
    f.knob(1967, 436, "RESONANCE 1");
    f.knob(2271, 436, "RESONANCE 2");
    f.text("SERIES", 2070, 580, 20); f.text("STEREO", 2119, 580, 20); f.text("PARALLEL", 2173, 580, 20);
    f.text("HP / LP", 2070, 595, 15); f.text("LP / LP", 2119, 595, 15); f.text("HP / LP", 2173, 595, 15);
    f.text("FILTER MODE", 2119, 616, 26);
    f.knob(1967, 633, "SPACING", true);
    f.knob(2271, 633, "ENVELOPE AMT", true);
    f.knob(2119, 770, "KB TRACKING");

    const auto &e = ink[envelopes];
    e.text("FILTER", 2732, 106, 28); e.text("AMPLITUDE", 3031, 106, 28);
    e.line(2871, 97, 2871, 841);
    for (int i = 0; i < 2; ++i) {
      const float left = i ? 2948.f : 2621.f, slot = i ? 3115.f : 2788.f;
      e.knob(left, 325, "ATTACK"); e.knob(left, 547, "DECAY"); e.knob(left, 770, "RELEASE");
      for (int j = 0; j <= 35; ++j) {
        const float y = 373 + 291.f * j / 35;
        const bool major = j % 5 == 0;
        g.setColour(e.ink.withAlpha(major ? 1.f : .6f));
        const float reach = major ? 61.f : 50.f;
        g.drawLine({Panel::at(slot - reach, y), Panel::at(slot + reach, y)}, major ? 3.f : 1.5f);
      }
      const auto c = Panel::at(slot, 518.5f);
      g.setColour(e.plate);
      g.fillRect(Rectangle<float>(26, 330).withCentre(c));
      g.setColour(Colours::black);
      g.fillRoundedRectangle(Rectangle<float>(13, 336).withCentre(c), 5);
      g.setColour(Colours::white.withAlpha(.14f));
      g.drawRoundedRectangle(Rectangle<float>(14, 337).withCentre(c), 5, 1.4f);
      e.text("SUSTAIN", slot, 730, nameSize);
    }

    const auto &d = ink[delay];
    d.knob(3373, 325, "TIME"); d.knob(3290, 479, "SPACING", true);
    d.knob(3457, 479, "FEEDBACK"); d.knob(3373, 633, "MIX");
    d.text("SYNC / TAP", 3329, 834, 25); d.text("PING PONG", 3419, 834, 25);

    const auto &v = ink[output];
    v.knob(3632, 325, "MAIN VOLUME");
    v.text("AMP ENV", 3584, 517, smallSize); v.text("SPLIT", 3633, 517, smallSize); v.text("DRONE", 3681, 517, smallSize);
    v.text("VCA MODE", 3632, 538, 26);
    const auto box = Rectangle<float>(138, 132).withCentre(Panel::at(3632, 641));
    if (coloured) {
      g.setColour(Panel::blue);
      g.fillRect(box);
      grain(g, box, .06f);
    } else {
      g.setColour(Panel::white);
      g.drawRect(box, 2.4f);
    }
    const Ink b{g, coloured ? Panel::black : Panel::white, coloured ? Panel::blue : Panel::black};
    b.text("PARAPHONY", 3632, 593, nameSize);
    b.text("1", 3598, 670, smallSize); b.text("2", 3632, 670, smallSize); b.text("4", 3666, 670, smallSize);
    b.text("VOICE MODE", 3632, 690, 25);
    v.text("MULTI TRIG", 3632, 834, nameSize);
    well(g, 182, 770, 3); well(g, 3373.5f, 770, 2); well(g, 3632, 770, 1);
  }
  // The dark cut-out a row of buttons sits in.
  void well(Graphics &g, float x, float y, int buttons) const {
    const auto r = Rectangle<float>(85.f * float(buttons) + 1, 88).withCentre(Panel::at(x, y));
    g.setColour(Colour(0xff0a0a0b));
    g.fillRoundedRectangle(r, 12);
    g.setColour(Colours::white.withAlpha(.13f));
    g.drawRoundedRectangle(r, 12, 1.6f);
  }
  // Glide, transport and wheels, left of the keys.
  static constexpr float keysX = 536, keysY = 990, keysH = 640;
  void printHands(Graphics &g) {
    const Rectangle<float> r(cheek, 990, keysX - cheek, keysH);
    g.setColour(Panel::black);
    g.fillRect(r);
    grain(g, r, .13f);
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(.7f), 0, 990, Colours::black.withAlpha(0.f), 0, 1030, false));
    g.fillRect(r.withHeight(40));
    const Ink ink{g, Panel::white, Panel::black};
    auto t = [&](String s, float x, float y, float size, Style st = plain, Colour c = {}) {
      ink.text(s, x - Panel::dx, y - Panel::dy, size, st, c);
    };
    Panel::sprite(g, Panel::art().knobShadow, 0, 1, 256, 256, {170, 1092}, 200, 200);
    ink.ticks(170 - Panel::dx, 1092 - Panel::dy);
    t("GLIDE", 170, 1163, nameSize, boxed, Panel::blue);
    well(g, 393 - Panel::dx, 1084 - Panel::dy, 3);
    t("[", 276, 1020, 21); t("KB ]", 317, 1020, 21); t("[ KEYS ]", 393, 1020, 21); t("[ KB", 469, 1020, 21); t("]", 510, 1020, 21);
    for (float side : {-1.f, 1.f}) {
      const float x = side < 0 ? 290.f : 496.f;
      Path arrow;
      arrow.addTriangle(x + side * 5, 1020, x - side * 4, 1015, x - side * 4, 1025);
      g.fillPath(arrow);
    }
    g.setColour(coloured ? Panel::yellow : Panel::white);
    g.fillRect(Rectangle<float>(262, 27).withCentre({393, 1148}));
    const Ink dark{g, Panel::black, Panel::yellow};
    int i = 0;
    for (auto *name : {"PLAY", "HOLD", "TAP"}) dark.text(name, 308 + 85.f * i++ - Panel::dx, 1148 - Panel::dy, 26);
    t("PITCH", 212, 1560, nameSize, boxed, Panel::blue);
    t("MOD", 400, 1560, nameSize);
  }

  // -------------------------------------------------------------- Controls --
  OwnedArray<Knob> knobs;
  OwnedArray<Panel::Selector> selectors;
  OwnedArray<Panel::Toggle> toggles;
  OwnedArray<Panel::Led> leds;
  OwnedArray<Lamp> lamps;
  OwnedArray<Panel::SyncLamp> syncs;
  Panel::Fader filterSustain, ampSustain;
  Panel::Wheel pitch, wheel;
  std::vector<std::unique_ptr<State::SliderAttachment>> sliderLinks;
  std::vector<std::unique_ptr<State::ButtonAttachment>> buttonLinks;
  Knob *arpFree = nullptr, *arpDivision = nullptr, *freeTime = nullptr, *freeSpacing = nullptr,
       *syncTime = nullptr, *syncSpacing = nullptr, *resonance2 = nullptr, *cutoff = nullptr;
  Lamp *tap = nullptr, *delayTap = nullptr, *ping = nullptr, *multi = nullptr, *syncAll = nullptr,
       *rest = nullptr, *tie = nullptr, *ratchet = nullptr, *play = nullptr, *holdKey = nullptr;
  Panel::Toggle *mode = nullptr, *bank = nullptr;
  Panel::Selector *sequence = nullptr;
  Panel::Led *arpLed, *modLed, *lfoLed, *delayLed;
  TextButton lower{"Keyboard down an octave"}, higher{"Keyboard up an octave"};
  Component *keyboard = nullptr;
  std::function<void(int)> shiftKeys;

  float raw(const String &id) const { return cables.raw(id); }
  void set(const String &id, float v) { cables.set(id, v); }

  static String seconds(double ms) {
    return ms >= 1000 ? String(ms / 1000, 2) + " seconds" : String(roundToInt(ms)) + " ms";
  }
  String valueText(const String &id, double v) const {
    if (id == "cutoff") {
      const auto hz = cutoffHz(v, s.wide->load() > .5f);
      return hz >= 1000 ? String(hz / 1000, 2) + " kHz" : String(roundToInt(hz)) + " Hz";
    }
    if (id.startsWith("osc") && id.endsWith("Tune")) {
      const int i = id.substring(3, 4).getIntValue() - 1;
      const auto cents = roundToInt(MixerModel::tune(float(v), sound.span(i), false, false));
      if (cents % 100 == 0 && cents) return String(cents > 0 ? "+" : "") + String(cents / 100) + " semitones";
      return String(cents > 0 ? "+" : "") + String(cents) + " cents";
    }
    if (id == "mainHz" || id == "auxRate" || id == "arpRate") return String(v, v >= 100 ? 0 : 2) + " Hz";
    if (id == "timeMs" || id == "offsetMs") return String(roundToInt(v)) + " ms";
    if (id == "glide") return v < 1 ? String("Off") : seconds(v);
    if (id == "pitchAmt") return String(roundToInt(v)) + " cents";
    if (id == "space" || id == "envDepth" || id == "cutAmt")
      return String(v > 0 ? "+" : "") + String(v, 2) + " octaves";
    if (id == "widthAmt") return String(roundToInt(v / .09 * 100)) + "%";
    for (auto &d : details)
      if (id == d.id && d.hi > 100)
        return seconds(envelopeMs(v, d.hi, s.extended->load() > .5f));
    return String(roundToInt(v * 100)) + "%";
  }
  // Common to every control: menu, readout and hint.
  void adopt(Panel::Control &c, String label, String hint) {
    c.label = label;
    if (hint.isNotEmpty()) {
      c.hint = [hint] { return hint; };
      c.setTooltip(hint);
    }
    c.setTitle(label);
    c.moved = [this](Panel::Control &k, bool held) { touch(k, held); };
    c.asked = [this](Panel::Control &k) { showMenu(k); };
    addAndMakeVisible(c);
  }
  void place(Component &c, float x, float y) { c.setCentrePosition(Panel::at(x, y).toInt()); }
  Knob *knob(String id, float x, float y, String label, String hint, float size = 86) {
    auto *k = knobs.add(new Knob(size));
    adopt(*k, label, hint);
    k->setName(id);
    place(*k, x, y);
    sliderLinks.push_back(std::make_unique<State::SliderAttachment>(s.state, id, *k));
    k->textFromValueFunction = [this, id](double v) { return valueText(id, v); };
    k->setTitle(s.state.getParameter(id)->getName(64));
    return k;
  }
  Panel::Selector *selector(float x, float y, String label, String hint, int first, std::vector<int> choices) {
    auto *k = selectors.add(new Panel::Selector(first, std::move(choices)));
    adopt(*k, label, hint);
    place(*k, x, y);
    return k;
  }
  Panel::Toggle *toggle(float x, float y, int gap, String label, String hint) {
    auto *k = toggles.add(new Panel::Toggle(gap));
    adopt(*k, label, hint);
    k->setTopLeftPosition(Panel::at(x, y).toInt() - Point<int>(k->getWidth() / 2, 55));
    return k;
  }
  Lamp *lamp(float x, float y, String label, Lamp::Tint tint, String hint, String id = {}) {
    auto *k = lamps.add(new Lamp(label, tint));
    addAndMakeVisible(k);
    k->setTitle(label);
    k->hint = [hint] { return hint; };
    k->setTooltip(hint);
    k->setMouseClickGrabsKeyboardFocus(false);
    place(*k, x, y);
    if (id.isNotEmpty()) {
      k->setClickingTogglesState(true);
      buttonLinks.push_back(std::make_unique<State::ButtonAttachment>(s.state, id, *k));
    }
    return k;
  }
  Panel::Led *led(float x, float y) {
    auto *k = leds.add(new Panel::Led);
    addAndMakeVisible(k);
    place(*k, x, y);
    return k;
  }
  void choiceText(Panel::Control &c, StringArray names) {
    c.textFromValueFunction = [names](double v) { return names[int(v)]; };
  }

  InstrumentPanel(Instrument &inst, ArpPanel &a, FlowPanel &f, SoundPanel &c)
      : s(inst), arp(a), flow(f), sound(c), cables(inst.state) {
    setSize(Panel::width, Panel::height);
    addAndMakeVisible(plate);
    plate.setBounds(getLocalBounds());
    buildArp();
    buildModulation();
    buildOscillators();
    buildFilters();
    buildEnvelopes();
    buildDelayAndOutput();
    buildHands();
    addAndMakeVisible(cables);
    cables.setBounds(0, 0, Panel::width, 990);
    cables.controlAt = [this](Point<float> p) { return controlAt(p); };
    cables.advice = [this](int node) { return advice(node); };
    addAndMakeVisible(readout);
    readout.setVisible(false);
    s.addListener(this);
    for (auto *p : s.getParameters())
      if (auto *r = dynamic_cast<RangedAudioParameter *>(p)) byIndex[p->getParameterIndex()] = r;
  }
  ~InstrumentPanel() override { s.removeListener(this); }
  bool controlAt(Point<float> p) {
    for (auto *child : getChildren())
      if (child != &plate && child != &cables && child->isVisible() && child != &readout) {
        const auto local = child->getLocalPoint(this, p).toInt();
        bool clicks = false, inner = false;
        child->getInterceptsMouseClicks(clicks, inner);
        if (clicks && child->getLocalBounds().contains(local) && child->hitTest(local.x, local.y)) return true;
      }
    return false;
  }

  // Sequencer panel state -------------------------------------------------
  int lastSequence = 1;
  int slot() const { return int(raw("sequence")) - 1; }
  bool recording() const { return slot() >= 0 && s.sequences.recording.load() == slot(); }
  void chooseMode(int m) {
    if (m == 0) {
      if (slot() >= 0) lastSequence = slot() + 1;
      s.sequences.recording.store(-1);
      set("sequence", 0);
    } else {
      if (slot() < 0) set("sequence", float(lastSequence));
      arp.update(arp.key, arp.hz);
      s.sequences.recording.store(m == 2 ? slot() : -1);
    }
    refresh();
  }
  void chooseSlot(int row, int number) { // Four sequences in each of three banks.
    const int next = row * 4 + number;
    if (next == slot()) return;
    s.sequences.recording.store(-1);
    lastSequence = next + 1;
    set("sequence", float(next + 1));
    refresh();
  }
  int bankShown() const { return slot() >= 0 ? slot() / 4 : (lastSequence - 1) / 4; }
  int numberShown() const { return slot() >= 0 ? slot() % 4 : (lastSequence - 1) % 4; }
  void buildArp() {
    arpFree = knob("arpRate", 182, 325, "RATE", "How fast the arpeggio or sequence plays. Right-click to lock it to your song's tempo.");
    arpDivision = knobs.add(new Knob(86));
    adopt(*arpDivision, "RATE / DIV", "How many steps play per beat of your song. Right-click to run at any speed instead.");
    place(*arpDivision, 182, 325);
    arpDivision->setName("arpClock");
    arpDivision->setTitle("Arp division");
    arpDivision->numeric = false;
    arpDivision->setRange(1, 6, 1);
    arpDivision->detents = 6;
    // Faster is clockwise, like the free rate.
    static constexpr int order[]{6, 5, 4, 3, 2, 1};
    arpDivision->setDoubleClickReturnValue(true, 4);
    arpDivision->textFromValueFunction = [](double v) {
      static const char *names[]{"1/4 notes", "1/8 notes", "1/8 triplets", "1/16 notes", "1/16 triplets", "1/32 notes"};
      return String(names[jlimit(0, 5, int(v) - 1)]);
    };
    arpDivision->onValueChange = [this] { set("arpClock", float(order[int(arpDivision->getValue()) - 1])); };
    arpFree->menu = arpDivision->menu = [this](PopupMenu &m) {
      const bool free = raw("arpClock") == 0;
      m.addItem("Lock to the song's tempo", true, !free, [this] { set("arpClock", 3); refresh(); });
      m.addItem("Run at any speed", true, free, [this] { set("arpClock", 0); refresh(); });
    };
    arpLed = led(182, 414);

    mode = toggle(102, 440, 43, "MODE", {});
    mode->hint = [this] {
      if (recording())
        return "Recording into sequence " + String(numberShown() + 1) + ", bank " + String(bankShown() + 1) + " (" +
               String(s.sequences.slots[slot()].length.load()) + " steps). Play notes to add steps, press REST for a gap, then flip back to SEQ.";
      return String("ARP plays the notes you hold one at a time. SEQ plays a recorded pattern. REC records one: each note you play becomes a step.");
    };
    mode->setTooltip("Arpeggiate held notes, play a recorded sequence, or record one.");
    choiceText(*mode, {"Arpeggiator", "Sequencer", "Recording"});
    mode->onValueChange = [this] { chooseMode(int(mode->getValue())); };
    mode->menu = [this](PopupMenu &m) {
      if (slot() < 0) return;
      const int n = slot();
      m.addItem("Clear this sequence", s.sequences.slots[n].length.load() > 0, false, [this, n] {
        s.sequences.slots[n].length.store(0);
        arp.update(arp.key, arp.hz);
        refresh();
      });
    };
    auto *direction = toggle(102, 540, 46, "DIRECTION", "ORD plays notes in the order you pressed them. FW/BW runs up and back down. RND picks at random.");
    direction->attach(*s.state.getParameter("arpOrder"), {0, 1, 2});
    choiceText(*direction, {"In order", "Forwards and back", "Random"});
    bank = toggle(102, 638, 26, "OCT / BANK", {});
    bank->hint = [this] {
      return slot() < 0 ? String("Spreads the arpeggio over 1, 2 or 3 octaves.")
                        : String("Picks one of three banks. Each bank holds four sequences.");
    };
    bank->setTooltip("Octave range in ARP mode, sequence bank in SEQ mode.");
    bank->textFromValueFunction = [this](double v) {
      return slot() < 0 ? String(int(v) + 1) + (v > 0 ? " octaves" : " octave") : "Bank " + String(int(v) + 1);
    };
    bank->onValueChange = [this] {
      const int v = int(bank->getValue());
      if (slot() < 0) set("arpOct", float(v));
      else chooseSlot(v, numberShown());
    };
    sequence = selector(266, 537, "SEQUENCE", {}, 1, {0, 1, 2, 3});
    sequence->hint = [this] {
      const int n = bankShown() * 4 + numberShown(), steps = s.sequences.slots[n].length.load();
      return "Chooses which recorded pattern plays. This one " + (steps ? "has " + String(steps) + " steps." : String("is empty: flip MODE to REC and play some notes.")) +
             (slot() < 0 ? " Flip MODE to SEQ to hear it." : "");
    };
    sequence->setTooltip("Choose one of the four sequences in this bank.");
    sequence->textFromValueFunction = [this](double v) { return "Sequence " + String(int(v) + 1) + ", bank " + String(bankShown() + 1); };
    sequence->onValueChange = [this] { chooseSlot(bankShown(), int(sequence->getValue())); };

    rest = lamp(97, 770, "REST", Lamp::blue, "While recording: adds a silent step.");
    tie = lamp(182, 770, "TIE", Lamp::green, "While recording: joins the next note to the last one, so they play as one long note.");
    ratchet = lamp(267, 770, "RATCHET", Lamp::yellow, "While recording: makes the next steps stutter, 1 to 8 quick repeats. Click again for more, right-click for one.");
    rest->onClick = [this] { if (slot() >= 0) arp.rest.onClick(); refresh(); };
    tie->onClick = [this] { if (slot() >= 0) arp.tie.onClick(); refresh(); };
    ratchet->onClick = [this] { setRatchet(s.sequences.repeats.load() % 8 + 1); };
    ratchet->asked = [this] { setRatchet(1); };
    for (auto *b : {rest, tie, ratchet})
      b->hint = [this, b, text = b->getTooltip()] {
        return slot() < 0 ? text + " Flip MODE to REC first."
             : b == ratchet ? text + " Now: " + String(s.sequences.repeats.load()) + "x." : text;
      };
  }
  void setRatchet(int n) {
    arp.ratchet.setSelectedId(n, sendNotificationSync);
    refresh();
  }

  void buildModulation() {
    knob("mainHz", 509, 325, "RATE", "Speed of the main wobble. Slow for sweeps, around 5 Hz for vibrato, very fast for growling tones.");
    modLed = led(509, 414);
    auto *shape = selector(426, 534, "WAVEFORM", "The shape of the wobble: smooth, sliding, switching, stepping or random.", 0, {0, 1, 2, 3, 4, 5, 6});
    shape->attach(*s.state.getParameter("shapeMain"));
    choiceText(*shape, {"Sine: smooth", "Saw: falls, then jumps up", "Ramp: rises, then drops", "Square: switches", "Steps", "Smooth random", "Random jumps"});
    auto needsWheel = [this](String text) {
      return [this, text] { return raw("wheelMin") <= 0 && wheel.getValue() < 1 ? text + " You'll hear it when you push the MOD wheel up." : text; };
    };
    knob("pitchAmt", 592, 534, "PITCH AMT", "How far the wobble bends the pitch.")->hint = needsWheel("How far the wobble bends the pitch (vibrato).");
    knob("cutAmt", 426, 770, "CUTOFF AMT", "How far the wobble opens and closes the filter.")->hint = needsWheel("How far the wobble opens and closes the filter (wah-wah).");
    knob("widthAmt", 592, 770, "PULSE WIDTH AMT", "How far the wobble thins and fattens square and pulse waves.")->hint =
        needsWheel("How far the wobble thins and fattens the tone. Works on square and pulse waves.");
    auto *assign = toggle(509, 636, 43, "PITCH MOD ASSIGN", "Which oscillators PITCH AMT bends: 1 and 3, all four, or 2 and 4.");
    assign->attach(*s.state.getParameter("pitchGroup"), {1, 0, 2});
    choiceText(*assign, {"Oscillators 1 and 3", "All oscillators", "Oscillators 2 and 4"});
    const float ax[]{775, 775, 2446}, ay[]{325, 633, 325};
    for (int i = 0; i < 3; ++i) {
      auto *k = knob(cvId(5 + 4 * i), ax[i], ay[i], "ATTENUATOR " + String(i + 1),
                     "Sets how strongly a cable acts: plug into INPUT, out of OUTPUT. The middle is silent, left turns it upside down.");
      k->hint = [this, i] {
        const int in = PanelCables::inFor(Feeds::attenuator, i);
        return cables.occupied(in)
                   ? String("How strongly this cable acts. The middle is off, right is stronger, left is upside down.")
                   : String("A volume knob for a cable. Plug a cable into INPUT below, take another from OUTPUT, and set the strength here.");
      };
    }
    knob("auxRate", 2446, 633, "LFO RATE", "Speed of the second wobble. It does nothing until you run a cable from TRI OUT or SQUARE OUT.")->hint = [this] {
      const bool used = cables.occupied(PanelCables::outWith(ControlVoltage::auxTriangle)) ||
                        cables.occupied(PanelCables::outWith(ControlVoltage::auxSquare)) || raw("auxAmt") != 0;
      return String("Speed of the second wobble.") + (used ? "" : " Run a cable from TRI OUT or SQUARE OUT to put it to work.");
    };
    lfoLed = led(2446, 721);
  }

  void buildOscillators() {
    const StringArray feet{"32': two octaves down", "16': an octave down", "8': normal pitch", "4': an octave up", "2': two octaves up"};
    const StringArray tones{"Sine: pure", "Triangle: soft", "Saw: bright", "Square: hollow", "Pulse: thin and reedy"};
    const int mx[]{1634, 1801, 1634, 1801}, my[]{534, 534, 770, 770};
    for (int i = 0; i < 4; ++i) {
      const float x = 958 + 167.f * i;
      const String n(i + 1);
      auto *octave = selector(x, 324, "OCTAVE " + n, "How high oscillator " + n + " plays. 8' is normal pitch.", 0, {0, 1, 2, 3, 4});
      octave->attach(*s.state.getParameter(osc(i) + "Range"));
      choiceText(*octave, feet);
      auto *shape = selector(x, 770, "WAVEFORM " + n, "The basic tone of oscillator " + n + ": soft, bright or hollow.", 0, {4, 3, 1, 2, 5});
      // Following the shared waveform shows as whichever shape that is.
      shape->resolve = [this](int v) { return v ? v : int(raw("wave")) + 1; };
      shape->attach(*s.state.getParameter(osc(i) + "Shape"));
      shape->setDoubleClickReturnValue(false, 0);
      choiceText(*shape, tones);
      if (i) {
        auto *f = knob(osc(i) + "Tune", x, 534, "FREQUENCY " + n, "Tunes oscillator " + n + " against oscillator 1. A touch either side of the middle thickens the sound.");
        f->hint = [this, i, n] {
          return sound.span(i) == 0 ? "Tunes oscillator " + n + ", but its tuning range is set to zero in More settings."
                                    : "Tunes oscillator " + n + " against oscillator 1. A touch either side of the middle thickens the sound.";
        };
        auto *b = syncs.add(new Panel::SyncLamp(String(i) + " to " + n));
        addAndMakeVisible(b);
        place(*b, x - 34, 633);
        b->setBounds(b->getBounds().withPosition((Panel::at(x, 633) - Point<float>(66, 32)).toInt()));
        b->setClickingTogglesState(true);
        b->setTitle(syncLabels[i]);
        b->setMouseClickGrabsKeyboardFocus(false);
        const String text = "Locks oscillator " + n + " to oscillator " + String(i) + ", so turning FREQUENCY tears the tone instead of changing the note.";
        b->setTooltip(text);
        b->hint = [this, text] { return raw(syncIds[0]) > .5f ? text : text + " Press SYNC ENABLE to hear it."; };
        buttonLinks.push_back(std::make_unique<State::ButtonAttachment>(s.state, syncIds[i], *b));
      }
      knob(osc(i) + "Level", float(mx[i]), float(my[i]), "OSCILLATOR " + n, "How loud oscillator " + n + " is in the mix.");
    }
    syncAll = lamp(958, 534, "SYNC ENABLE", Lamp::red, "Master switch for the three small lights to the right, which lock oscillators together for ripping, tearing tones.", syncIds[0]);
    knob("noise", 1718, 325, "NOISE", "How much hiss is mixed in. Good for wind, breath and drums.");
  }

  // Marks on the cutoff scale: 200 Hz and 2 kHz sit where they are printed.
  static double cutoffPart(double v) {
    const double x = std::log(jlimit(40., 18000., v));
    auto leg = [&](double a, double b, double p, double q) { return p + (q - p) * (x - std::log(a)) / (std::log(b) - std::log(a)); };
    return v <= 200 ? leg(40, 200, 0, .3) : v <= 2000 ? leg(200, 2000, .3, .7) : leg(2000, 18000, .7, 1);
  }
  static double cutoffValue(double p) {
    auto leg = [&](double a, double b, double from, double to) { return a * std::pow(b / a, (p - from) / (to - from)); };
    return jlimit(40., 18000., p <= .3 ? leg(40, 200, 0, .3) : p <= .7 ? leg(200, 2000, .3, .7) : leg(2000, 18000, .7, 1));
  }
  void buildFilters() {
    cutoff = knob("cutoff", 2119, 342, "CUTOFF", "The main tone control. Left is dark and muffled, right is bright and open.", 118);
    cutoff->setNormalisableRange({40., 18000., [](double, double, double p) { return cutoffValue(p); },
                                  [](double, double, double v) { return cutoffPart(v); },
                                  [](double a, double b, double v) { return jlimit(a, b, v); }});
    knob("res", 1967, 436, "RESONANCE 1", "Adds a whistling edge right at the cutoff. Turn it high for squelch.");
    resonance2 = knob("resB", 2271, 436, "RESONANCE 2", "The same edge for the second filter. It follows RESONANCE 1 until you turn it.");
    // Shows the first knob while the two are joined. A turn separates them.
    resonance2->onDragStart = [this] {
      if (raw("link") == 0) {
        auto *p = s.state.getParameter("resB"); // The drag is already this knob's gesture.
        p->setValueNotifyingHost(p->convertTo0to1(raw("res")));
        set("link", 1);
      }
    };
    resonance2->menu = [this](PopupMenu &m) {
      m.addItem("Follow RESONANCE 1", true, raw("link") == 0, [this] { set("link", raw("link") == 0 ? 1.f : 0.f); refresh(); });
    };
    resonance2->hint = [this] {
      return raw("link") == 0 ? String("The same edge for the second filter. It follows RESONANCE 1 until you turn it.")
                              : String("A whistling edge at the second filter's cutoff. Right-click to make it follow RESONANCE 1 again.");
    };
    auto *kind = toggle(2119, 534, 56, "FILTER MODE", "How the two filters share the sound: one after the other, one per ear, or side by side.");
    kind->attach(*s.state.getParameter("routing"), {0, 2, 1});
    choiceText(*kind, {"Series: one after the other", "Stereo: one per ear", "Parallel: side by side"});
    knob("space", 1967, 633, "SPACING", "Moves the two filters apart. In stereo mode that makes left and right sound different.");
    knob("envDepth", 2271, 633, "ENVELOPE AMT", "How far the filter envelope opens the filters on each note. Left of the middle closes them instead.");
    knob("tracking", 2119, 770, "KB TRACKING", "Makes higher notes brighter, the way real instruments are.");
  }

  void buildEnvelopes() {
    const char *names[2][4]{{"filterAttack", "filterDecay", "filterSustain", "filterRelease"}, {"attack", "ampDecay", "ampSustain", "release"}};
    for (int i = 0; i < 2; ++i) {
      const float x = i ? 2948.f : 2621.f;
      const String what = i ? "volume" : "brightness", which = i ? "AMPLITUDE " : "FILTER ";
      auto filterNote = [this, i](String text) {
        return [this, i, text] { return i == 0 && std::abs(raw("envDepth")) < .02f ? text + " Turn ENVELOPE AMT away from the middle to hear it." : text; };
      };
      auto add = [&](int j, float y, String label, String text) { knob(names[i][j], x, y, which + label, text)->hint = filterNote(text); };
      add(0, 325, "ATTACK", i ? "How long each note takes to fade in." : "How long the brightness takes to rise on each note.");
      add(1, 547, "DECAY", "How long the " + what + " takes to fall to the SUSTAIN level.");
      add(3, 770, "RELEASE", "How long the " + what + " takes to fade after you let go.");
      auto &f = i ? ampSustain : filterSustain;
      const String text = i ? "How loud a note stays while you hold it. All the way down makes it a pluck."
                            : "How bright a note stays while you hold it.";
      adopt(f, which + "SUSTAIN", text);
      f.hint = filterNote(text);
      f.setName(names[i][2]);
      place(f, i ? 3115.f : 2788.f, 518.5f);
      sliderLinks.push_back(std::make_unique<State::SliderAttachment>(s.state, names[i][2], f));
      f.textFromValueFunction = [](double v) { return String(roundToInt(v * 100)) + "%"; };
      f.setTitle(s.state.getParameter(names[i][2])->getName(64));
    }
  }

  // Delay -----------------------------------------------------------------
  static constexpr double holdMs = 800;
  int savedDivision = 5;
  double delayStart = 0, tapStart = 0;
  bool armingTap = false;
  static String rhythm(int index) {
    static const char *names[]{"Free", "1/16 note", "1/8 triplet", "1/8 note", "Dotted 1/8", "1/4 note", "Dotted 1/4"};
    return names[std::clamp(index, 0, 6)];
  }
  bool isPing() const { return raw("cross") == 2 || (!raw("cross") && raw("ember") > .5f); }
  bool tapped() const { return raw("division") && raw("delayTapActive") && !raw(clockRowId(4)); }
  // A short press joins or leaves the clock. A long press starts tap tempo.
  void delayPress(double now, double held) {
    const int div = int(raw("division"));
    if (div) savedDivision = div;
    if (held >= holdMs) {
      flow.lastHit = -1;
      flow.intervals = 0;
      if (tapped()) {
        set("division", 0);
        set("delayTapActive", 0);
        armingTap = false;
      } else armingTap = !armingTap;
    } else if (armingTap || tapped()) {
      flow.tapAt(now);
      if (tapped()) armingTap = false;
    } else if (div) {
      set("division", 0);
    } else {
      if (raw("delayTapActive")) set("delayTapActive", 0);
      if (!raw(clockRowId(4)) && !raw("echoClock") && !s.hasHostTempo.load()) set("echoClock", 1);
      set("division", float(savedDivision));
    }
    refresh();
  }
  // Spacing reads as a distance from Time. A stored left division of zero
  // keeps a millisecond offset instead.
  void turnClock(bool spacing, int v) {
    const int right = int(raw("division")), left = int(raw("echoLeft"));
    if (!right) return;
    if (!spacing) set("division", float(v));
    if (spacing || left) {
      const int next = std::clamp(spacing ? right + v : v + left - right, 1, 6);
      if (next != left) set("echoLeft", float(next));
    }
    refresh();
  }
  void refreshDelay(double now) {
    const int div = int(raw("division")), left = int(raw("echoLeft"));
    if (div) savedDivision = div;
    freeTime->setVisible(!div);
    freeSpacing->setVisible(!div);
    syncTime->setVisible(div != 0);
    syncSpacing->setVisible(div != 0);
    if (div) {
      syncTime->setValue(div, dontSendNotification);
      const int offset = roundToInt(raw("offsetMs"));
      syncSpacing->setValue(left ? left - div : (offset > 0) - (offset < 0), dontSendNotification);
    }
    const bool active = tapped();
    if (active) armingTap = false;
    const bool held = delayTap->isDown() && delayStart > 0 && now - delayStart >= holdMs;
    const bool entering = armingTap || active;
    flow.refreshTap(now);
    delayTap->light(held ? !entering : armingTap ? std::fmod(now, 500.) < 250 : active ? (s.panelLights.load() & 64u) != 0 : div != 0);
    ping->light(isPing());
  }
  String tapStatus() const {
    if (armingTap || (tapped() && flow.lastHit >= 0 && flow.intervals < 2))
      return "Tap the beat: " + String(flow.lastHit >= 0 ? flow.intervals + 1 : 0) + " of 3 taps so far.";
    if (tapped()) return "Echoes follow your tapped tempo, " + String(roundToInt(raw("delayBpm"))) + " BPM. Tap again to change it, hold to stop.";
    if (raw("division")) return "Echoes are locked to the tempo. Click to set the time by hand, or hold for a second and then tap your own tempo.";
    return "Click to lock the echoes to the song's tempo. Hold for a second to tap your own tempo.";
  }
  void buildDelayAndOutput() {
    freeTime = knob("timeMs", 3373, 325, "TIME", "The gap between echoes. Moving it while they ring bends their pitch, like tape.");
    freeSpacing = knob("offsetMs", 3290, 479, "SPACING", "Makes the left echo arrive earlier or later than the right one.");
    auto synced = [this](float x, float y, String label, String hint, bool spacing) {
      auto *k = knobs.add(new Knob(86));
      adopt(*k, label, hint);
      place(*k, x, y);
      k->numeric = false;
      k->setRange(spacing ? -5 : 1, spacing ? 5 : 6, 1);
      k->detents = spacing ? 11 : 6;
      k->setDoubleClickReturnValue(true, spacing ? 0 : 5);
      k->setName(spacing ? "echoLeft" : "division");
      k->setTitle(spacing ? "Left delay division relative to right" : "Clocked delay time");
      k->onValueChange = [this, k, spacing] { turnClock(spacing, roundToInt(k->getValue())); };
      k->textFromValueFunction = [this, spacing](double v) {
        if (!spacing) return rhythm(roundToInt(v));
        const int left = int(raw("echoLeft")), offset = roundToInt(raw("offsetMs"));
        return "Left: " + (left ? rhythm(left) : (offset > 0 ? "+" : "") + String(offset) + " ms");
      };
      return k;
    };
    syncTime = synced(3373, 325, "TIME", "The gap between echoes, as a note length.", false);
    syncSpacing = synced(3290, 479, "SPACING", "Gives the left echo a longer or shorter note length than the right.", true);
    delayLed = led(3373, 414);
    auto heard = [this](String text) { return [this, text] { return raw("wet") < .005f ? text + " Turn MIX up to hear the echoes." : text; }; };
    for (auto *k : {freeTime, freeSpacing, syncTime, syncSpacing}) k->hint = heard(k->getTooltip());
    knob("feedback", 3457, 479, "FEEDBACK", "How many times the echo repeats. Near the top it goes on and on.")->hint =
        heard("How many times the echo repeats. Near the top it goes on and on.");
    knob("wet", 3373, 633, "MIX", "How loud the echoes are. All the way left turns them off.");
    delayTap = lamp(3331, 770, "SYNC / TAP", Lamp::yellow, "Click to lock the echoes to the song's tempo. Hold for a second to tap your own tempo.");
    delayTap->hint = [this] { return tapStatus(); };
    delayTap->onStateChange = [this] { if (delayTap->isDown() && delayStart == 0) delayStart = Time::getMillisecondCounterHiRes(); };
    delayTap->onClick = [this] {
      const double now = Time::getMillisecondCounterHiRes(), held = delayStart > 0 ? now - delayStart : 0;
      delayStart = 0;
      delayPress(now, held);
    };
    ping = lamp(3416, 770, "PING PONG", Lamp::blue, "Bounces the echoes from side to side.");
    ping->onClick = [this] { set("cross", isPing() ? 1.f : 2.f); refresh(); };
    ping->hint = heard("Bounces the echoes from side to side.");

    knob("master", 3632, 325, "MAIN VOLUME", "Overall loudness.");
    auto *vca = toggle(3632, 479, 46, "VCA MODE", "AMP ENV: the amplitude envelope shapes every note. SPLIT: each side gets its own envelope. DRONE: sound never stops.");
    vca->attach(*s.state.getParameter("vca"), {0, 1, 2});
    choiceText(*vca, {"Notes fade with the amplitude envelope", "Filter 1 and 2 use separate envelopes", "Always on"});
    auto *voices = toggle(3632, 633, 34, "VOICE MODE", "How many notes you can hold at once. With 1, all four oscillators stack on a single fat note. With 4, each note gets one.");
    voices->attach(*s.state.getParameter("voices"), {0, 1, 2});
    choiceText(*voices, {"One note, four oscillators", "Two notes", "Four notes"});
    multi = lamp(3632, 770, "MULTI TRIG", Lamp::red, "On: every new key restarts the envelopes. Off: notes played smoothly together share one.");
    multi->onClick = [this] { set("trigger", raw("trigger") > 0 ? 0.f : 1.f); refresh(); };
  }

  // Left hand ---------------------------------------------------------------
  void buildHands() {
    auto at = [](Component &c, float x, float y) { c.setCentrePosition(int(x), int(y)); };
    at(*knob("glide", 0, 0, "GLIDE", "How long the pitch takes to slide from one note to the next."), 170, 1092);
    play = lamp(0, 0, "PLAY", Lamp::green, "Starts the arpeggiator or sequencer. Then hold some notes.", "arpOn");
    holdKey = lamp(0, 0, "HOLD", Lamp::blue, "Keeps notes going after you let go of the keys.", "arpHold");
    tap = lamp(0, 0, "TAP", Lamp::yellow, "Tap this in time to set the arpeggio's tempo.");
    at(*play, 308, 1084);
    at(*holdKey, 393, 1084);
    at(*tap, 478, 1084);
    tap->hint = [this] {
      if (arp.following) return String("The tempo is coming from a clock, so tapping is off.");
      const auto bpm = raw("tapBpm");
      return bpm >= 30 ? "Running at your tapped tempo, " + String(roundToInt(bpm)) + " BPM. Hold for a second to go back to the song's tempo."
                       : String("Tap this in time to set the arpeggio's own tempo. Right now it follows the song.");
    };
    tap->onStateChange = [this] { if (tap->isDown() && tapStart == 0) tapStart = Time::getMillisecondCounterHiRes(); };
    tap->onClick = [this] {
      const double now = Time::getMillisecondCounterHiRes();
      if (tapStart > 0 && now - tapStart >= 950) arp.host.onClick();
      else arp.tapAt(now);
      tapStart = 0;
      refresh();
    };
    adopt(pitch, "PITCH WHEEL", "Bends the notes you're holding. It springs back when you let go.");
    adopt(wheel, "MOD WHEEL", "Fades in the wobble from the MODULATION section.");
    pitch.setRange(-8192, 8191, 1);
    wheel.setRange(0, 127, 1);
    pitch.setValue(0, dontSendNotification);
    pitch.setTitle("Pitch wheel");
    wheel.setTitle("Mod wheel");
    pitch.setDoubleClickReturnValue(true, 0);
    at(pitch, 212, 1370);
    at(wheel, 400, 1370);
    pitch.textFromValueFunction = [](double v) { return String(roundToInt(v / 81.92)) + "%"; };
    wheel.textFromValueFunction = [](double v) { return String(roundToInt(v / 1.27)) + "%"; };
    pitch.onValueChange = [this] { s.bridge.handleIncomingMidiMessage(nullptr, MidiMessage::pitchWheel(1, 8192 + int(pitch.getValue()))); };
    pitch.onDragEnd = [this] { pitch.setValue(0, sendNotificationSync); };
    wheel.onValueChange = [this] { s.bridge.handleIncomingMidiMessage(nullptr, MidiMessage::controllerEvent(1, 1, int(wheel.getValue()))); };
    int i = 0;
    for (auto *b : {&lower, &higher}) {
      addAndMakeVisible(b);
      b->setAlpha(0); // The printed legend is the button's face.
      b->setBounds(Rectangle<int>(84, 34).withCentre({i ? 478 : 308, 1020}));
      b->setMouseClickGrabsKeyboardFocus(false);
      b->setTooltip(i ? "Moves the on-screen keys up an octave." : "Moves the on-screen keys down an octave.");
      b->onClick = [this, step = i ? 1 : -1] { if (shiftKeys) shiftKeys(step); };
      ++i;
    }
  }
  void setKeyboard(Component &c) {
    keyboard = &c;
    addAndMakeVisible(c);
    c.setBounds(int(keysX), int(keysY), 29 * 112, int(keysH));
    cables.toFront(false);
    readout.toFront(false);
  }

  // ------------------------------------------------------- Value readout --
  struct Readout final : Component {
    String name, value;
    static Font face() { return Panel::body(40); }
    void paint(Graphics &g) override {
      const auto r = getLocalBounds().toFloat().reduced(10);
      g.setColour(Colours::black.withAlpha(.12f));
      for (int i = 5; i > 0; --i) g.fillRoundedRectangle(r.expanded(float(i)).translated(-1, 3), 6);
      g.setColour(Colour(0xfff4f1ea));
      g.fillRoundedRectangle(r, 4);
      g.setColour(Colour(0xff141416));
      g.setFont(face());
      g.drawFittedText(value, r.toNearestInt().reduced(12, 0), Justification::centred, 1);
    }
    Readout() { setInterceptsMouseClicks(false, false); }
  } readout;
  double readoutUntil = 0;
  Component::SafePointer<Panel::Control> touched;
  void touch(Panel::Control &c, bool held) {
    touched = &c;
    readoutUntil = held ? 1.e15 : Time::getMillisecondCounterHiRes() + 1100;
    cables.turning = held;
    cables.repaint();
    showReadout();
  }
  void showReadout() {
    if (!touched) return;
    readout.value = touched->getTextFromValue(touched->getValue());
    const int w = jmax(150, int(Panel::textWidth(Readout::face(), readout.value)) + 62);
    auto r = Rectangle<int>(w, 74).withCentre(touched->getBounds().getCentre());
    const bool big = touched == static_cast<Panel::Control *>(cutoff);
    const auto body = touched->getBounds().getHeight() > 250 ? 0 : big ? 112 : 92;
    r = body ? r.translated(0, -body) : r.withCentre({touched->getBounds().getCentreX() + 90 + w / 2, touched->getBounds().getCentreY()});
    readout.setBounds(r.constrainedWithin(getLocalBounds()));
    readout.setVisible(true);
    readout.repaint();
  }
  // Typed values are read in the units the readout shows.
  static double number(String t) {
    t = t.toLowerCase().trim();
    double v = t.retainCharacters("0123456789.-").getDoubleValue();
    if (t.contains("semitone")) return v * 100;
    if (t.contains("khz") || (t.endsWithChar('k')) || (t.contains("second") && !t.contains("ms"))) v *= 1000;
    return v;
  }
  void type(Panel::Control &c, const String &text) {
    if (!text.containsAnyOf("0123456789")) return;
    const double goal = number(text);
    const auto old = c.getValue();
    auto reads = [&](double part) { return number(c.getTextFromValue(c.proportionOfLengthToValue(part))); };
    // Many positions can read alike. Settle in the middle of those that match.
    const bool rising = reads(1) >= reads(0);
    auto edge = [&](bool past) {
      double lo = 0, hi = 1;
      for (int i = 0; i < 40; ++i) {
        const double mid = (lo + hi) * .5, v = reads(mid);
        const bool before = rising ? (past ? v <= goal : v < goal) : (past ? v >= goal : v > goal);
        (before ? lo : hi) = mid;
      }
      return (lo + hi) * .5;
    };
    ScopedPointerGesture gesture(c);
    c.setValue(c.proportionOfLengthToValue((edge(false) + edge(true)) * .5), sendNotificationSync);
    if (c.getValue() != old) touch(c, false);
  }
  struct ScopedPointerGesture {
    Slider::ScopedDragNotification drag;
    explicit ScopedPointerGesture(Slider &s) : drag(s) {}
  };
  std::unique_ptr<TextEditor> typing;
  void beginTyping(Panel::Control &c) {
    readout.setVisible(false);
    typing = std::make_unique<TextEditor>();
    typing->setFont(Readout::face());
    typing->setJustification(Justification::centred);
    typing->setText(c.getTextFromValue(c.getValue()), dontSendNotification);
    typing->setTitle("Value for " + c.label);
    addAndMakeVisible(*typing);
    typing->setBounds(Rectangle<int>(240, 64).withCentre(c.getBounds().getCentre().translated(0, -84)).constrainedWithin(getLocalBounds()));
    typing->selectAll();
    typing->grabKeyboardFocus();
    auto close = [this] {
      MessageManager::callAsync([safe = SafePointer<InstrumentPanel>(this)] {
        if (!safe || !safe->typing) return;
        // Otherwise JUCE hands the focus to some other knob.
        if (safe->typing->hasKeyboardFocus(true)) unfocusAllComponents();
        safe->typing.reset();
      });
    };
    typing->onReturnKey = [this, close, safe = SafePointer<Panel::Control>(&c)] {
      if (safe) type(*safe, typing->getText());
      close();
    };
    typing->onEscapeKey = typing->onFocusLost = close;
  }
  void showMenu(Panel::Control &c) {
    PopupMenu m;
    m.setLookAndFeel(&getLookAndFeel());
    m.addSectionHeader(c.label);
    auto safe = SafePointer<Panel::Control>(&c);
    if (c.numeric) m.addItem("Type a value...", [this, safe] { if (safe) beginTyping(*safe); });
    if (c.isDoubleClickReturnEnabled())
      m.addItem("Reset", [this, safe] {
        if (!safe) return;
        ScopedPointerGesture gesture(*safe);
        safe->setValue(safe->getDoubleClickReturnValue(), sendNotificationSync);
        touch(*safe, false);
      });
    if (c.menu) c.menu(m);
    m.showMenuAsync(PopupMenu::Options().withMousePosition());
  }

  // ----------------------------------------------------------------- Undo --
  // One gesture is one step, whichever page made it. Changes that land in the
  // same moment, such as moving a plug or loading a sound, undo together.
  struct Change { RangedAudioParameter *param; float before, after; };
  using Step = std::vector<Change>;
  std::vector<Step> past, future;
  Step open;
  std::map<int, RangedAudioParameter *> byIndex;
  std::map<int, float> started;
  bool replaying = false;
  std::function<void()> historyChanged;
  void audioProcessorParameterChanged(AudioProcessor *, int, float) override {}
  void audioProcessorChanged(AudioProcessor *, const ChangeDetails &) override {}
  void audioProcessorParameterChangeGestureBegin(AudioProcessor *, int i) override {
    if (!replaying && MessageManager::existsAndIsCurrentThread() && byIndex.count(i)) started[i] = byIndex[i]->getValue();
  }
  void audioProcessorParameterChangeGestureEnd(AudioProcessor *, int i) override {
    if (replaying || !MessageManager::existsAndIsCurrentThread()) return;
    const auto it = started.find(i);
    if (it == started.end()) return;
    auto *p = byIndex[i];
    if (it->second != p->getValue()) {
      open.push_back({p, it->second, p->getValue()});
      triggerAsyncUpdate();
    }
    started.erase(it);
  }
  void handleAsyncUpdate() override { commit(); }
  void commit() {
    cancelPendingUpdate();
    if (open.empty()) return;
    past.push_back(std::move(open));
    open.clear();
    if (past.size() > 200) past.erase(past.begin());
    future.clear();
    if (historyChanged) historyChanged();
  }
  // False when there is nothing to undo or redo.
  bool replay(bool forward) {
    commit();
    auto &from = forward ? future : past;
    if (from.empty()) return false;
    auto step = std::move(from.back());
    from.pop_back();
    replaying = true;
    auto apply = [&](const Change &c) {
      c.param->beginChangeGesture();
      c.param->setValueNotifyingHost(forward ? c.after : c.before);
      c.param->endChangeGesture();
    };
    if (forward) for (auto &c : step) apply(c);
    else for (auto it = step.rbegin(); it != step.rend(); ++it) apply(*it);
    replaying = false;
    (forward ? past : future).push_back(std::move(step));
    refresh();
    if (historyChanged) historyChanged();
    return true;
  }
  void forget() {
    cancelPendingUpdate();
    open.clear();
    past.clear();
    future.clear();
    started.clear();
    if (historyChanged) historyChanged();
  }

  // ---------------------------------------------------------- Patch ideas --
  struct Idea {
    const char *name, *text;
    std::vector<std::pair<const char *, const char *>> wires; // Socket titles, out then in.
    std::vector<std::pair<String, float>> settings;
  };
  static const std::vector<Idea> &ideas() {
    static const std::vector<Idea> list{
        {"Slow wobble", "The second LFO opens and closes the filters",
         {{"LFO triangle out", "Attenuator 3 input"}, {"Attenuator 3 output", "Filter cutoff 1 in"}},
         {{"auxRate", .8f}, {cvId(13), .45f}}},
        {"Robot bell", "Oscillator 4 shakes oscillator 1 so fast that it rings",
         {{"Oscillator 4 wave out", "Oscillator 1 linear FM in"}}, {{"osc4Tune", 700}}},
        {"Siren", "The main wobble sweeps the pitch up and down",
         {{"Modulation wave out", "Attenuator 1 input"}, {"Attenuator 1 output", "Oscillator 1 pitch in"}},
         {{"mainHz", .4f}, {"shapeMain", 0}, {cvId(5), .35f}}},
        {"Random robot", "The filter jumps to a new random place, over and over",
         {{"Modulation S/H out", "Attenuator 2 input"}, {"Attenuator 2 output", "Filter cutoff 1 in"}},
         {{"mainHz", 8}, {cvId(9), .55f}}},
        {"Plays itself", "The volume envelope restarts itself each time it finishes",
         {{"Amplitude envelope end out", "Amplitude envelope trigger in"}, {"Amplitude envelope end out", "Filter envelope trigger in"}},
         {{"ampSustain", 0}, {"ampDecay", 260}, {"attack", 20}}},
        {"Bouncing sides", "Left and right take turns",
         {{"LFO triangle out", "Output VCA 1 CV in"}, {"LFO triangle out", "Attenuator 3 input"}, {"Attenuator 3 output", "Output VCA 2 CV in"}},
         {{"auxRate", 3}, {cvId(13), -1}}},
        {"Growl", "Oscillator 1 shakes the filter at the speed of sound",
         {{"Oscillator 1 wave out", "Attenuator 2 input"}, {"Attenuator 2 output", "Filter cutoff 1 in"}}, {{cvId(9), .5f}}},
        {"Wind", "Hiss goes through the filters while a random wobble moves them",
         {{"Modulation noise out", "Filter 1 in"}, {"Modulation noise out", "Filter 2 in"}, {"Modulation wave out", "Attenuator 2 input"}, {"Attenuator 2 output", "Filter cutoff 1 in"}},
         {{"shapeMain", 5}, {"mainHz", .6f}, {cvId(9), .4f}, {"cutoff", 900}, {"res", .55f}}}};
    return list;
  }
  static int find(const char *title) {
    for (int n = 0; n < PanelCables::nodeCount; ++n)
      if (String(PanelCables::socket(n).title) == title) return n;
    jassertfalse;
    return -1;
  }
  void apply(const Idea &idea) {
    commit();
    cables.unplugAll();
    for (auto &[id, v] : idea.settings) set(id, v);
    for (auto &[from, to] : idea.wires) cables.join(find(from), find(to));
    commit();
    refresh();
  }

  // ---------------------------------------------------------------- Hints --
  String advice(int node) const {
    if (!PanelCables::isIn(node)) return {};
    const auto &in = inSockets[node - outCount];
    auto quiet = [this](String id) { return raw(id) < .005f; };
    switch (in.feeds) {
    case Feeds::width: {
      const int shape = int(raw(osc(in.index) + "Shape")), wave = shape ? shape : int(raw("wave")) + 1;
      if (wave != 2 && wave != 5) return "Set WAVEFORM " + String(in.index + 1) + " to square or pulse to hear it.";
      break;
    }
    case Feeds::mixer:
      if (quiet(osc(in.index) + "Level")) return "Turn up OSCILLATOR " + String(in.index + 1) + " in the mixer to hear it.";
      break;
    case Feeds::audio:
      if (in.index == 0 && quiet("noise")) return "Turn up NOISE in the mixer to hear it.";
      if (in.index >= 5 && quiet("wet")) return "Turn up MIX in the delay to hear it.";
      break;
    case Feeds::control:
      if ((in.index == ControlVoltage::time1 || in.index == ControlVoltage::time2 || in.index == ControlVoltage::feedback) && quiet("wet"))
        return "Turn up MIX in the delay to hear it.";
      break;
    default: break;
    }
    return {};
  }

  // -------------------------------------------------------------- Refresh --
  unsigned lastLights = 0;
  int shownSpan = 0;
  void refresh() {
    cables.refresh();
    cables.animate();
    arp.setFollowing(s.clockPatched());
    const int n = slot();
    if (n >= 0) lastSequence = n + 1;
    const bool rec = recording();
    mode->setValue(n < 0 ? 0 : rec ? 2 : 1, dontSendNotification);
    bank->setValue(n < 0 ? int(raw("arpOct")) : bankShown(), dontSendNotification);
    sequence->setValue(numberShown(), dontSendNotification);
    const int ratio = int(raw("arpClock"));
    arpFree->setVisible(ratio == 0);
    arpDivision->setVisible(ratio != 0);
    if (ratio) arpDivision->setValue(7 - ratio, dontSendNotification);
    arpFree->setEnabled(!arp.following);
    const int steps = n >= 0 ? s.sequences.slots[n].length.load() : 0;
    const auto last = steps ? s.sequences.slots[n].data[steps - 1].load() : 1;
    rest->light(rec && steps && last == 0);
    tie->light(n >= 0 && arp.tie.getToggleState());
    ratchet->light(n >= 0 && s.sequences.repeats.load() > 1);
    tap->setEnabled(!arp.following);
    tap->light(!arp.following && raw("tapBpm") >= 30);
    refreshDelay(Time::getMillisecondCounterHiRes());
    multi->light(raw("trigger") > 0);
    if (raw("link") == 0) resonance2->setValue(raw("res"), dontSendNotification);
    else resonance2->setValue(raw("resB"), dontSendNotification);
    for (auto *k : selectors)
      if (k->resolve && k->link) k->link->sendInitialUpdate();
    for (auto *k : knobs)
      if (k->getName().endsWith("Tune")) k->setEnabled(sound.span(k->getName().substring(3, 4).getIntValue() - 1) != 0);
    const auto mask = s.panelLights.load();
    const Colour red(0xffff2a18);
    arpLed->set(mask & 1u);
    modLed->set(mask & 2u);
    lfoLed->set(mask & 4u);
    delayLed->set(mask & 8u, mask & 16u ? Colour(0xffffb52e) : mask & 32u ? Colour(0xff53f07a) : red);
    lastLights = mask;
    if (readout.isVisible()) {
      if (Time::getMillisecondCounterHiRes() > readoutUntil) readout.setVisible(false);
      else showReadout();
    }
  }
};
