#include "Engine.h"
#include <cassert>
#include <iostream>
using CV = ControlVoltage;
int main() {
  for (int sr : {44100, 48000, 96000}) {
    Engine e(sr);
    e.arp.enable(e, true);
    e.arp.press(e, 48, .25f);
    e.arp.press(e, 67, .8f);
    e.stepInput = 1;
    e.resetInput = 2;
    e.modSync = 1;
    e.mod.rateHz = .07f;
    e.cv.atten[3] = {CV::sampleHold, CV::dc, CV::cut1, .5f};
    e.cv.atten[4] = {CV::stepVelocity, CV::dc, CV::cut2, 1};
    e.cv.atten[5] = {CV::stepPitch, CV::dc, CV::open, 1};
    float last = 0;
    int attacks = 0;
    for (int i = 0; i < sr; i++) {
      int n = sr / 8;
      bool edge = i % n == 30;
      bool reset = i == 2 * n + 100;
      e.external = {float(i % n >= 30 && i % n < 130),
                    float(i >= 2 * n + 100 && i < 4 * n + 200)};
      e.tick();
      if (i < 30)
        assert(e.arp.sounding == -1);
      if (edge || reset) {
        bool higher = i / n == 1 || i / n == 5 || i / n == 7;
        assert(e.arp.sounding == (higher ? 67 : 48));
        assert(e.cv.output[4] == (higher ? .8f : .25f));
        assert(std::abs(e.cv.output[5] - (higher ? 7 : -12) / 60.f) < 1e-6);
        assert(e.arp.clockGate());
        ++attacks;
      }
      if (i && !reset) {
        if (edge)
          assert(e.cv.output[3] != last);
        else
          assert(e.cv.output[3] == last);
      }
      last = e.cv.output[3];
    }
    assert(attacks == 9);
    e.arp.lift(e, 48);
    e.arp.lift(e, 67);
    e.tick();
    assert(!e.arp.clockGate() && e.arp.sounding < 0);
    e.runInput = 1;
    for (float level : {.8f, .2f, .09f}) {
      e.external[0] = level;
      e.tick();
      assert(e.arp.active == (level > .1f));
    }
    e.cv.values[CV::arpRate] = .5f;
    e.arp.stepHz = 4;
    assert(e.arpSpeed() == 16);
    e.arpDivision = 5;
    assert(std::abs(e.arpSpeed() - 12) < .001);
    Modulation mod;
    mod.auxShape = 1;
    mod.auxHz = 1;
    mod.rateHz = 2;
    for (int i = 0; i < sr; i++) {
      auto o = mod.next(1.f / sr, 1, 0, 0, i == sr / 4, float(i));
      assert(o.triangle == o.auxSquare);
      if (i == sr / 4) {
        assert(std::abs(o.sine) < .0001 && o.sampleHold == i);
        assert(std::abs(o.auxTri) < .001 && o.auxSquare == 1);
      }
      if (i == sr / 4 + 10)
        assert(o.sampleHold == sr / 4);
      if (i == sr - 1)
        assert(o.auxSquare == -1 && o.sampleHold > sr * .74);
    }
    std::cout << sr
              << " Hz pulse steps, held reset, run gate hysteresis, step pitch "
                 "and velocity, S/H, simultaneous aux shapes, free and synced "
                 "speed PASS\n";
  }
}
