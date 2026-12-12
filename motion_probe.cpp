#include "Engine.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
void check(bool b) {
  if (!b)
    throw std::runtime_error("modulation regression");
}
int main() {
  std::ofstream raw("build/motion.f32", std::ios::binary);
  for (int rate : {44100, 48000, 96000}) {
    Modulation m;
    m.wheel = 1;
    m.group = 1;
    m.pwm = .07f;
    m.filterOctaves = 2;
    m.auxOctaves = 1;
    int crossings = 0;
    float prior = 0;
    for (int n = 0; n < rate * 2; n++) {
      auto o = m.next(1.f / rate, .005f);
      check(o.cents[0] == o.cents[2] && !o.cents[1] && !o.cents[3]);
      check(std::abs(o.width) <= .07001 && std::abs(o.octaves) <= 3.001);
      if (n == rate / 20)
        check(std::abs(o.cents[0] - 35) < .01);
      if (n == rate)
        check(std::abs(o.octaves - 1) < .001);
      if (prior <= 0 && o.cents[0] > 0)
        ++crossings;
      prior = o.cents[0];
    }
    check(crossings == 10);
    for (float width : {0.f, .045f, .09f})
      for (int drive : {1, 7}) {
        Engine e(rate, .155f);
        e.candidate = 1;
        e.factor = 4;
        e.count = 1;
        e.wave = 4;
        e.drive = drive;
        e.cutoff = 16000;
        e.spacing = 0;
        e.mod.wheel = 1;
        e.mod.pitchCents = 0;
        e.mod.rateHz = 4;
        e.mod.pwm = width;
        e.on(105);
        for (int n = -rate / 4; n < rate; ++n) {
          auto s = e.tick();
          check(std::isfinite(s[0]) && std::abs(s[0]) < 1);
          if (n >= 0)
            raw.write(reinterpret_cast<char *>(s.data()), 4);
        }
      }
  }
  return raw.good() ? 0 : 1;
}
