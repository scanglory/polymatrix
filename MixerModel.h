#pragma once
#include <algorithm>
#include <cmath>
// Normalized design hypothesis for the asymmetric mixer. At unity drive,
// one full-scale source reaches 0.8 before the knee. The two limits are
// intentionally different. See docs/MIXER.md for provenance and limitations.
struct MixerModel {
  static float shape(float input) noexcept {
    float rail = input < 0 ? .40f : .90f;
    float magnitude = std::abs(input), knee = .72f * rail;
    if (magnitude <= knee)
      return input;
    return std::copysign(
        knee + (rail - knee) * std::tanh((magnitude - knee) / (rail - knee)),
        input);
  }
  static float taper(float x) noexcept { return x * x * x; }
  static float bus(float sum, float drive) noexcept {
    return shape(.8f * sum * drive);
  }
  static float tune(float cents, int span, bool expanded,
                    bool synced) noexcept {
    int range = expanded && synced ? 24 : span;
    return range == 12 ? cents : cents * (range / 12.f);
  }
};
