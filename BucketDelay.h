#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

// One virtual charge-transfer line. Slot count and detector constants are
// modeling choices, not measured component values. Each clock event moves
// one sample into and one sample out of the circular store.
class BucketDelay {
  static constexpr int slots = 4096;
  std::array<float, slots> charge{};
  int head = 0, filled = 0;
  double phase = 0;
  float previous = 0, held = 0, encoder = 0, decoder = 0;
  std::array<float, 4> input{};
  std::array<float, 2> output{};
  const float attack, release;
  float envelope(float &level, float sample) const noexcept {
    // Smooth absolute-value detector. Limit gain at silence.
    float target = std::abs(sample);
    level += (target > level ? attack : release) * (target - level);
    return level;
  }

public:
  explicit BucketDelay(float rate)
      : attack(1 - std::exp(-1 / (.0015f * rate))),
        release(1 - std::exp(-1 / (.035f * rate))) {}
  void stop() noexcept {
    head = filled = 0;
    phase = 0;
    previous = held = encoder = decoder = 0;
    input = {};
    output = {};
  }
  bool ready() const noexcept { return filled == slots; }
  float tick(float x, float ms, float rate, float dark) noexcept {
    constexpr float reference = .25f;
    const double clock = 1000. * slots / std::clamp(ms, 35.f, 3000.f);
    const double speed = clock / rate;
    const float cutoff = std::min({float(clock * .44), 13000.f, .35f * rate}) *
                         (1.f - .48f * dark);
    const float a =
        1 - std::exp(-2 * std::numbers::pi_v<float> * cutoff / rate);
    // Compress before bandwidth limiting. A bounded transfer handles attacks
    // that outrun the level detector.
    x *= std::sqrt(reference / std::max(.025f, envelope(encoder, x)));
    x = std::tanh(x);
    for (auto &p : input) {
      p += a * (x - p);
      x = p;
    }
    phase += speed;
    while (phase >= 1.) {
      phase -= 1.;
      held = ready() ? charge[head] : 0.f;
      charge[head] = std::lerp(previous, x, float(1. - phase / speed));
      if (++head == slots)
        head = 0;
      if (filled < slots)
        ++filled;
    }
    previous = x;
    x = held;
    for (auto &p : output) {
      p += a * (x - p);
      x = p;
    }
    float expansion = std::max(.31622777f, envelope(decoder, x) / reference);
    return std::tanh(x * expansion);
  }
};
