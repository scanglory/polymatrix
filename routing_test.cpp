#include "Engine.h"
#include <iostream>
#include <stdexcept>

int main() {
  for (int rate : {44100, 48000, 96000}) {
    // Verify each replacement can pass an independent left or right signal.
    for (int input = 0; input < 7; ++input) {
      Engine insert(rate);
      insert.gain = {};
      insert.vcaMode = 2;
      insert.timeMs = 40;
      insert.depthMs = insert.spacingMs = insert.feedback = 0;
      insert.delay = input >= 5 ? 1 : 0;
      insert.noise = input == 0 ? 1 : 0;
      int ch = input > 0 && input % 2 == 0;
      insert.jack[input] = 2 + ch;
      float peak = 0;
      for (int n = 0; n < rate / 8; n++) {
        insert.external[ch] = .2f * std::sin(6.2831853f * 300 * n / rate);
        auto frame = insert.tick();
        if (input > 0 && frame[1 - ch] != 0)
          throw std::runtime_error("insert crosstalk");
        if (input >= 5 && n < rate * .039 && frame[ch] != 0)
          throw std::runtime_error("delay send in dry signal");
        peak = std::max(peak, std::abs(frame[ch]));
      }
      if (peak < .001f)
        throw std::runtime_error("silent insert");
    }
    std::cout << rate
              << " Hz seven external overrides and delay dry isolation PASS\n";
    // MIDI 69 is one octave above the tracking pivot.
    Engine tracked(rate), fixed(rate), split(rate);
    for (auto *e : {&tracked, &fixed, &split}) {
      e->candidate = 1;
      e->factor = 4;
      e->spacing = 0;
      e->res = 0.1f;
      e->cutoff = 2000;
      e->on(69);
    }
    tracked.cutoff = 1000;
    tracked.tracking = 1;
    split.res2 = 0.85f;
    double diff = 0;
    for (int i = 0; i < rate / 4; ++i) {
      auto a = tracked.tick(), b = fixed.tick(), c = split.tick();
      if (a != b || b[0] != b[1] || b[0] != c[0])
        throw std::runtime_error("tracking or channel leak");
      diff += std::abs(c[1] - b[1]);
    }
    if (!(diff > 1))
      throw std::runtime_error("resonance inactive");
    for (int route : {0, 1, 2}) {
      Engine e(rate);
      e.candidate = 1;
      e.factor = 4;
      e.route = route;
      e.tracking = 1;
      e.res = 1;
      e.res2 = 0.97f;
      e.drive = 7;
      e.on(57);
      float peak = 0;
      for (int i = 0; i < rate; ++i) {
        if (i == rate / 4)
          e.on(81);
        if (i == rate / 2)
          e.off(81);
        if (i == rate * 3 / 4)
          e.off(57);
        e.spacing = 6.f * i / rate - 3;
        auto s = e.tick();
        if (route != 2 && s[0] != s[1])
          throw std::runtime_error("route mismatch");
        for (auto x : s) {
          if (!std::isfinite(x) || std::abs(x) > 8 ||
              (i > rate * .96 && x != 0))
            throw std::runtime_error("unstable or stuck note");
          peak = std::max(peak, std::abs(x));
        }
      }
      if (peak < 0.001)
        throw std::runtime_error("silent route");
      std::cout << rate << " Hz route " << route << " peak " << peak
                << " PASS\n";
    }
  }
}
