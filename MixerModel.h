#pragma once
#include <algorithm>
#include <cmath>
// Normalized design hypothesis for the asymmetric mixer. At unity drive,
// one full-scale source reaches 0.8 before the knee. The two limits are
// intentionally different. See docs/MIXER.md for provenance and limitations.
struct MixerModel {
  struct Curve {
    float negative, positive, knee;
  };
  static constexpr Curve original{.40f,.90f,.72f};
  static float shape(float input, Curve curve = original) noexcept {
    float rail = input < 0 ? curve.negative : curve.positive;
    float magnitude = std::abs(input), knee = curve.knee * rail;
    if (magnitude <= knee)
      return input;
    return std::copysign(
        knee + (rail - knee) * std::tanh((magnitude - knee) / (rail - knee)),
        input);
  }
  static float taper(float x) noexcept { return x * x * x; }
  // First knee reached by a bipolar unit-peak signal.
  static float onset(float drive, float exponent, Curve curve = original) noexcept {
    return std::pow((std::min(curve.negative,curve.positive) * curve.knee) / (.8f * drive), 1.f / exponent);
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
  static float bus(float sum, float drive, Curve curve = original) noexcept {
    return shape(.8f * sum * drive, curve);
  }
  static float tune(float cents, int span, bool expanded,
                    bool synced) noexcept {
    int range = expanded && synced ? 24 : span;
    return range == 12 ? cents : cents * (range / 12.f);
  }
};
