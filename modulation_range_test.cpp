#include "Engine.h"
#include <iostream>
#include <stdexcept>

static void check(bool ok) {
  if (!ok)
    throw std::runtime_error("modulation range mismatch");
}

int main() {
  for (int rate : {44100, 48000, 96000}) {
    for (bool extend : {false, true}) {
      for (float cv : {0.f, .5f}) {
        Modulation mod;
        mod.mainShape = 3;
        mod.unipolarSquare = extend;
        mod.extendAux = extend;
        mod.auxHz = 520;
        int count = 0;
        float previous = 0, low = 1, high = -1;
        for (int i = 0; i < rate; i++) {
          auto out = mod.next(1.f / rate, 1, 0, cv);
          if (out.auxSquare > previous)
            ++count;
          previous = out.auxSquare;
          low = std::min(low, out.sine);
          high = std::max(high, out.sine);
        }
        check(high == 1 && low == (extend ? 0 : -1));
        check(std::abs(count - (extend && cv ? 620 : 520)) <= 1);
      }
    }
    Engine a(rate), b(rate);
    using C = ControlVoltage;
    for (auto *e : {&a, &b}) {
      e->noiseHighPass = 6000;
      e->mod.rateHz = 51;
      e->cv.atten[0] = {C::noise, C::dc, C::cut1, 1};
      e->cv.atten[2] = {C::sampleHold, C::dc, C::open, 1};
    }
    b.filterNoiseOut = false;
    int samples = 0;
    for (int n = 0; n < rate; n++) {
      float state = a.noiseLP, held = a.cv.output[2];
      a.tick();
      b.tick();
      check(std::abs(a.cv.output[0] - (b.cv.output[0] - state)) < 1.e-6);
      if (a.cv.output[2] != held) {
        check(a.cv.output[2] == a.cv.output[0]);
        ++samples;
      }
    }
    check(std::abs(samples - 51) <= 1);
    std::cout << rate << " Hz square polarities, 520 knob / 620 CV, noise tap and sample-hold PASS\n";
  }
}
