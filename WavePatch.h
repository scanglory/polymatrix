#pragma once
#include "ControlVoltage.h"

// One utility output can drive several oscillator jacks. Evaluate an audio-rate
// product once per subframe, using the last complete oscillator frame so that
// oscillator order never changes the feedback delay.
struct WavePatch {
  using CV = ControlVoltage;
  std::array<int, 8> route{}; // FM, PWM for each oscillator. Zero = direct.
  unsigned used = 0;
  bool cascade = false;
  std::array<float, 6> amount{}, value{};
  struct Transition {
    int route = -1;
    float offset = 0, last = 0;
    float select(int next, float x, float alpha) noexcept {
      if (next != route) {
        offset = route < 0 ? 0 : last - x;
        route = next;
      }
      last = offset == 0 ? x : std::clamp(x + offset, -2.f, 2.f);
      if (offset == 0)
        return last;
      offset *= 1 - alpha;
      if (std::abs(offset) < 1.e-8f)
        offset = 0;
      return last;
    }
  };
  std::array<Transition, 8> transitions{};
  void connect(int jack, int row) noexcept {
    if (route[jack] == row)
      return;
    route[jack] = row;
    used = 0;
    for (int r : route)
      if (r)
        used |= 1u << (r - 1);
  }
  void prepare(CV &cv, float alpha) noexcept {
    cv.firstToOsc = (used & 1u) != 0;
    cascade = (used & 2u) && !cv.firstUsed();
    if (!used)
      return;
    for (int i = 0; i < 6; ++i)
      amount[i] += alpha * (cv.atten[i].amount - amount[i]);
  }
  void tick(const CV &cv, const CV::Inputs &in,
            const std::array<float, 4> &osc) noexcept {
    auto fetch = [&](int id) {
      return id >= CV::osc1 && id <= CV::osc4 ? osc[id - CV::osc1] : in[id];
    };
    for (int i = 0; i < 6; ++i) {
      if (!(used & (1u << i)) && !(i == 0 && cascade))
        continue;
      auto &row = cv.atten[i];
      float control = row.cv == CV::dc ? 0.f : fetch(row.cv);
      value[i] = fetch(row.source) * std::clamp(amount[i] + control, -1.f, 1.f);
      if (i == 1 && cascade)
        value[i] += value[0];
    }
  }
  float select(int jack, float direct, float alpha) noexcept {
    const int row = route[jack];
    return transitions[jack].select(
        row, row ? std::clamp(value[row - 1], -1.f, 1.f) : direct, alpha);
  }
};
