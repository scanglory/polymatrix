#include "UtilityDownsample.h"
#include <complex>
#include <iostream>
#include <stdexcept>

// Recover all four FIR phases by offsetting a unit impulse within a host frame.
int main() {
  using D = UtilityDownsample;
  D filter;
  std::array<double, D::size> h{};
  for (int phase = 0; phase < 4; ++phase) {
    D::History history;
    for (int frame = 0; frame < 3 * D::size / 4; ++frame) {
      D::Frame x{};
      if (frame == D::size / 4 - 1)
        x[phase] = 1;
      float y = history.down(x, filter.kernel);
      int tap = (frame - D::size / 4 + 1) * 4 + 3 - phase;
      if (tap >= 0 && tap < D::size)
        h[tap] = y;
      else if (y != 0)
        throw std::runtime_error("Stale samples after wrap");
    }
  }
  double dc = 0, center = 0, ripple = 0, worst = -200;
  for (int i = 0; i < D::size; ++i) {
    if (h[i] != h[D::size - 1 - i])
      throw std::runtime_error("FIR asymmetry");
    dc += h[i];
    center += i * h[i];
  }
  for (int n = 0; n <= 20000; ++n) {
    double f = n * .0001;
    std::complex<double> z = 0;
    for (int i = 0; i < D::size; ++i)
      z += h[i] * std::polar(1., -2 * std::numbers::pi * f * i / 4);
    double db = 20 * std::log10(std::max(std::abs(z), 1.e-12));
    if (f <= .42)
      ripple = std::max(ripple, std::abs(db));
    if (f >= .5)
      worst = std::max(worst, db);
  }
  std::cout << "Four phases, wrapped impulse, DC " << dc << ", group delay "
            << center / (4 * dc) << " host samples\n";
  std::cout << "20001 frequencies, through 0.42 Fs max error " << ripple
            << " dB, from 0.5 to 2 Fs max " << worst << " dB\n";
  if (std::abs(dc - 1) > 1.e-6 || std::abs(center / dc - 127.5) > 1.e-6 ||
      ripple > .02 || worst > -60)
    throw std::runtime_error("Utility FIR response");
}
