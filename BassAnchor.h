#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

// Fourth-order Linkwitz-Riley crossover. Both sides have the same phase
// response. The low band is the mono sum before the stereo processors.
struct BassAnchor {
  static constexpr std::array<int, 8> frequencies{0,   60,  80,  100,
                                                  120, 160, 200, 250};
  struct Section {
    double s1 = 0, s2 = 0;
    double tick(double x, double g, double h, bool high) noexcept {
      constexpr double k = std::numbers::sqrt2;
      double bp = h * (s1 + g * (x - s2)), lp = s2 + g * bp;
      s1 = 2 * bp - s1;
      s2 = 2 * lp - s2;
      return high ? x - k * bp - lp : lp;
    }
  };
  std::array<Section, 6> sections{};
  double hz = 0;
  float mix = 0;
  void process(float mono, float &left, float &right, int setting,
               float rate) noexcept {
    if (!setting && mix == 0)
      return;
    const int target = frequencies[std::clamp(setting, 0, 7)];
    if (!hz)
      hz = target;
    if (target)
      hz += std::min(1., 80. / rate) * (target - hz);
    mix = std::clamp(mix + (target ? 100.f : -100.f) / rate, 0.f, 1.f);
    if (!mix) {
      sections = {};
      hz = 0;
      return;
    }
    double g = std::tan(std::numbers::pi * hz / rate);
    double h = 1 / (1 + g * (g + std::numbers::sqrt2));
    auto branch = [&](int i, double x, bool high) {
      return sections[i + 1].tick(sections[i].tick(x, g, h, high), g, h, high);
    };
    double low = branch(0, mono, false);
    left = std::lerp(left, float(low + branch(2, left, true)), mix);
    right = std::lerp(right, float(low + branch(4, right, true)), mix);
  }
};
