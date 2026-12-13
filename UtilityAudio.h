#pragma once
#include "ControlVoltage.h"
#include <cmath>

// Audio branches from the six utility rows. Keep the CV path DC-coupled.
// A connection replaces the jack normal even when the utility gain is zero.
struct UtilityAudio {
  enum Input {
    off,
    mixer1,
    mixer2,
    mixer3,
    mixer4,
    noise,
    filter1,
    filter2,
    amp1,
    amp2,
    delay1,
    delay2,
    count
  };
  struct Port {
    unsigned mask = 0;
    float mix = 0, dc = 0, offset = 0, last = 0;
  };
  std::array<Port, count> ports{};
  std::array<float, 4> oscillator{};
  std::array<float, 6> gain{};
  bool active = false;

  void process(const ControlVoltage &cv, const ControlVoltage::Inputs &in,
               float alpha, float dcStep, bool first) noexcept {
    using CV = ControlVoltage;
    bool connected = false;
    for (int dest : cv.audio)
      connected |= dest != off;
    if (!connected && !active)
      return;
    std::array<float, count> sum{};
    std::array<unsigned, count> mask{};
    float cascade = 0;
    for (int i = 0; i < 6; ++i) {
      auto &row = cv.atten[i];
      int dest = cv.audio[i];
      // Smooth the knob, leaving audio-rate gain modulation intact.
      gain[i] += (first || !active ? 1.f : alpha) * (row.amount - gain[i]);
      auto input = [&](int id) {
        return id >= CV::osc1 && id <= CV::osc4 ? oscillator[id - CV::osc1]
                                                : in[id];
      };
      float value =
          input(row.source) *
          std::clamp(gain[i] + (row.cv == CV::dc ? 0.f : input(row.cv)), -1.f,
                     1.f);
      if (i == 0 && !cv.firstUsed())
        cascade = value;
      if (i == 1)
        value += cascade;
      if (dest != off) {
        sum[dest] += value;
        mask[dest] |= 1u << i;
      }
    }
    active = connected;
    for (int i = 1; i < count; ++i) {
      auto &p = ports[i];
      if (!mask[i] && p.mix == 0)
        continue;
      float x = std::clamp(sum[i], -2.f, 2.f);
      p.dc += dcStep * (x - p.dc);
      x -= p.dc;
      if (mask[i] != p.mask) {
        p.offset = p.mix > 0 ? p.last - x : 0;
        p.mask = mask[i];
      }
      p.last = x + p.offset;
      p.offset *= 1 - alpha;
      float end = mask[i] ? 1.f : 0.f;
      p.mix += (first ? 1.f : alpha) * (end - p.mix);
      if (std::abs(p.mix - end) < .00005f)
        p.mix = end;
      if (p.mix == 0)
        p = {};
      else
        active = true;
    }
  }
  float feed(int dest, float normal) const noexcept {
    auto &p = ports[dest];
    return p.mix == 0 ? normal : std::lerp(normal, p.last, p.mix);
  }
};
