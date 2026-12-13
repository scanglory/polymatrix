#include "BassAnchor.h"
#include <iostream>
#include <stdexcept>

int main() {
  for (int rate : {44100, 48000, 96000}) {
    double worst = 0, worstSide = 0;
    for (int mode = 1; mode <= 7; ++mode) {
      double fc = BassAnchor::frequencies[mode];
      for (double hz : {30., fc * .5, fc, fc * 2, 1000., 8000.}) {
        BassAnchor cross;
        double input = 0, output = 0, side = 0;
        for (int n = 0; n < rate * 3 / 4; ++n) {
          float x = .25f * std::sin(2 * std::numbers::pi * hz * n / rate);
          float l = 2 * x, r = 0;
          cross.process(x, l, r, mode, rate);
          if (n >= rate / 4) {
            input += x * x;
            output += (l + r) * (l + r) * .25;
            side += (l - r) * (l - r) * .25;
          }
        }
        double ratio = std::tan(std::numbers::pi * fc / rate) /
                       std::tan(std::numbers::pi * hz / rate);
        double expected = 1. / (1. + std::pow(ratio, 4));
        worst = std::max(worst, std::abs(10 * std::log10(output / input)));
        worstSide =
            std::max(worstSide, std::abs(std::sqrt(side / input) - expected));
      }
    }
    if (worst > .001 || worstSide > 1.e-5)
      throw std::runtime_error("Incorrect crossover");
    BassAnchor cross;
    float step = 0, previous = 0;
    for (int n = 0; n < rate * 2; ++n) {
      float x = .2f * std::sin(2 * std::numbers::pi * 60 * n / rate), l = x,
            r = -x;
      int mode = (n / (rate / 32)) % 4;
      cross.process(x, l, r, mode == 1 ? 1 : mode == 2 ? 7 : 0, rate);
      if (!std::isfinite(l + r) || std::max(std::abs(l), std::abs(r)) > 1)
        throw std::runtime_error("Unstable");
      step = std::max(step, std::abs(l - previous));
      previous = l;
    }
    if (step > .01 || cross.mix != 0)
      throw std::runtime_error("Switch transient");
    std::cout << rate << " Hz 42 cases, max mono dB error " << worst
              << ", max side gain error " << worstSide
              << ", automated peak step " << step << " PASS\n";
  }
}
