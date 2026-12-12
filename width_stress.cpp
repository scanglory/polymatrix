#include "Engine.h"
#include <cassert>
#include <iostream>
int main() {
  for (int sr : {44100, 48000, 96000}) {
    Engine e(sr, .155f);
    e.candidate = 1;
    e.factor = 4;
    e.amp.sustain = 1;
    e.on(93);
    e.hardSync = {true, true, true};
    e.cents = {0, 810, 1600, 2100};
    float peak = 0;
    for (int i = 0; i < sr * 2; i++) {
      if (i % 127 == 0) {
        int n = i / 127;
        e.offsetPulses = n % 2;
        e.wave = n % 3 ? 1 : 4;
        for (int j = 0; j < 4; j++) {
          e.pwmSource[j] = (n + j) % 10;
          e.fmSource[j] = (n + 2 * j) % 9;
          e.pulseDepth[j] = (n + j) % 2 ? .45 : -.45;
          e.fmHz[j] = (n + j) % 3 ? 2000 : -2000;
        }
      }
      e.external = {float(sin(i * .7)), float(cos(i * .6))};
      auto y = e.tick();
      for (int j = 0; j < 2; j++) {
        assert(std::isfinite(y[j]) && y[j] == e.preVolume[j]);
        peak = std::max(peak, std::abs(y[j]));
      }
      for (float v : e.oscTap)
        assert(std::isfinite(v));
    }
    assert(peak > .01 && peak < 2);
    std::cout << sr
              << " Hz width automation, extreme FM + PWM, hard sync chain and "
                 "pre-volume unity PASS peak "
              << peak << "\n";
  }
}
