#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

// Four utility samples in, one host sample out. The symmetric FIR runs
// once per output frame. A mirrored history keeps both halves contiguous.
struct UtilityDownsample {
  static constexpr int size = 256, half = size / 2;
  using Frame = std::array<float, 4>;
  using Kernel = std::array<float, half>;
  Kernel kernel{};
  UtilityDownsample() {
    constexpr double pi = std::numbers::pi;
    double sum = 0;
    for (int i = 0; i < half; ++i) {
      double d = i - (size - 1) * .5;
      double t = 2 * pi * i / (size - 1);
      double window = .42 - .5 * std::cos(t) + .08 * std::cos(2 * t);
      kernel[i] = float(window * std::sin(.23 * pi * d) / (pi * d));
      sum += 2 * kernel[i];
    }
    for (auto &x : kernel)
      x /= float(sum);
  }
  struct History {
    std::array<float, 2 * size> ring{};
    int head = 0;
    float down(const Frame &frame, const Kernel &kernel) noexcept {
      for (int i = 0; i < 4; ++i)
        ring[head + i] = ring[head + size + i] =
            std::clamp(frame[i], -2.f, 2.f);
      head = (head + 4) % size;
      const float *p = ring.data() + head;
      std::array<float, 4> y{};
      for (int i = 0; i < half; i += 4)
        for (int j = 0; j < 4; ++j)
          y[j] += kernel[i + j] * (p[i + j] + p[size - 1 - i - j]);
      return (y[0] + y[1]) + (y[2] + y[3]);
    }
  };
};
