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
  // A single unit-peak input first reaches the negative knee at this level.
  static float onset(float drive, float exponent) noexcept {
    return std::pow((.40f * .72f) / (.8f * drive), 1.f / exponent);
  }
  struct Channel {
    float previous = -1, power = -1, result = 0;
    float gain(float x, float exponent) noexcept {
      if (exponent == 3.f)
        return taper(x);
      if (x != previous || power != exponent) {
        previous = x;
        power = exponent;
        result = std::pow(x, exponent);
      }
      return result;
    }
  };
  static float bus(float sum, float drive) noexcept {
    return shape(.8f * sum * drive);
  }
  static float tune(float cents, int span, bool expanded,
                    bool synced) noexcept {
    int range = expanded && synced ? 24 : span;
    return range == 12 ? cents : cents * (range / 12.f);
  }
};
