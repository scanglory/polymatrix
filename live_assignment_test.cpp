#include "Engine.h"
#include <iostream>
#include <stdexcept>

static void equal(Engine &a, Engine &b) {
  for (int i = 0; i < 4; ++i)
    if (a.voiceActive(i) != b.voiceActive(i) ||
        a.assignedPitches()[i] != b.assignedPitches()[i])
      throw std::runtime_error("oscillator reassigned");
  for (int i = 0; i < 256; ++i)
    if (a.tick() != b.tick())
      throw std::runtime_error("audio changed");
}

int main() {
  int chords = 0, tails = 0;
  for (int mode : {1, 2, 4})
    for (int from = 0; from <= 10; ++from) {
      Engine base(48000);
      base.setVoices(mode);
      base.setAllocation(from);
      base.gateHoldMs = 30;
      for (int key : {48, 55, 60, 64, 72}) {
        base.on(key);
        for (int i = 0; i < 512; ++i)
          base.tick();
      }
      base.off(64);
      base.tick();
      for (int to = 0; to <= 10; ++to) {
        if (from && to && (from >= 7) == (to >= 7)) {
          auto a = base, b = base;
          b.setAllocation(to);
          equal(a,b);
          ++chords;
        }
        for (int next : {1, 2, 4}) {
          auto a = base;
          for (int key : {48, 55, 60, 72})
            a.off(key);
          auto b = a;
          b.setAllocation(to);
          b.setVoices(next);
          equal(a,b);
          b.on(42);
          int active = 0;
          for (int i = 0; i < 4; ++i)
            if (b.voiceActive(i)) {
              if (b.assignedPitches()[i] != 42)
                throw std::runtime_error("stale pitch");
              ++active;
            }
          if (active != (to == 0 || to >= 7 ? 4 : 4 / next))
            throw std::runtime_error("new mode ignored");
          ++tails;
        }
      }
    }
  std::cout << chords << " held transitions and " << tails
            << " release transitions with next attack PASS\n";
}
