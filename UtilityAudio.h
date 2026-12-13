#pragma once
#include "ControlVoltage.h"
#include "UtilityDownsample.h"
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
  using Frame = UtilityDownsample::Frame;
  UtilityDownsample filter;
  std::array<Frame, 4> raw{};
  ControlVoltage::Inputs previous{};
  bool oversample = true;
  // Track the DC estimate in both modes so a live switch can fade smoothly.
  // Only the four oscillator replacements and Noise enter the mixer.
  bool mixerDC = false;
  float coupling = 0;
  float quality = 0;
  struct Port {
    UtilityDownsample::History history;
    unsigned mask = 0;
    float mix = 0, dc = 0, offset = 0, last = 0;
  };
  std::array<Port, count> ports{};
  std::array<float, 4> oscillator{};
  std::array<float, 6> gain{};
  // Fade individual source selectors before multiplication and decimation.
  // Keep the previous mixture if another switch arrives during the fade.
  struct Selector {
    int target = -1;
    float mix = 1;
    std::array<float, ControlVoltage::sourceCount> prior{};
    void set(int id, float alpha) noexcept {
      if (target < 0) {
        target = id;
        mix = 1;
      } else if (target != id) {
        for (auto &weight : prior)
          weight *= 1 - mix;
        prior[target] += mix;
        target = id;
        mix = 0;
      }
      mix = std::min(1.f, mix + alpha);
    }
    template <typename Fetch>
    float sample(const Fetch &fetch, bool control) const noexcept {
      auto value = [&](int id) {
        return control && id == ControlVoltage::dc ? 0.f : fetch(id);
      };
      if (mix == 1)
        return value(target);
      float previous = 0;
      for (int j = 0; j < ControlVoltage::sourceCount; ++j)
        if (prior[j] != 0)
          previous += prior[j] * value(j);
      return std::lerp(previous, value(target), mix);
    }
  };
  std::array<Selector, 6> inputs{}, controls{};
  bool active = false;

  void process(const ControlVoltage &cv, const ControlVoltage::Inputs &in,
               float alpha, float dcStep, bool first) noexcept {
    using CV = ControlVoltage;
    const float targetDC = mixerDC ? 1.f : 0.f;
    coupling += (first ? 1.f : alpha) * (targetDC - coupling);
    if (std::abs(coupling - targetDC) < .00005f)
      coupling = targetDC;
    bool connected = false;
    for (int i = 0; i < 6; ++i)
      connected |= cv.audioMask(i) != 0;
    if (!connected && !active)
      return;
    const bool starting = quality == 0 && oversample;
    float target = oversample ? 1.f : 0.f;
    quality += (first || !active ? 1.f : alpha) * (target - quality);
    if (std::abs(quality - target) < .00005f)
      quality = target;
    std::array<float, count> sum{};
    std::array<Frame, count> high{};
    Frame carry{};
    std::array<unsigned, count> mask{};
    float cascade = 0;
    for (int i = 0; i < 6; ++i) {
      auto &row = cv.atten[i];
      unsigned destinations = cv.audioMask(i);
      // Smooth the knob, leaving audio-rate gain modulation intact.
      gain[i] += (first || !active ? 1.f : alpha) * (row.amount - gain[i]);
      if (!destinations && !(i == 0 && cv.audioMask(1) && !cv.firstUsed())) {
        inputs[i].target = controls[i].target = -1;
        continue;
      }
      inputs[i].set(row.source, alpha);
      controls[i].set(row.cv, alpha);
      auto multiply = [&](const auto &fetch) {
        return inputs[i].sample(fetch, false) *
               std::clamp(gain[i] + controls[i].sample(fetch, true), -1.f, 1.f);
      };
      Frame samples{};
      if (quality > 0) {
        for (int j = 0; j < 4; ++j) {
          auto fetch = [&](int id) {
            if (id >= CV::osc1 && id <= CV::osc4)
              return raw[j][id - CV::osc1];
            if (first || !active)
              return in[id];
            return previous[id] + .25f * (j + 1) * (in[id] - previous[id]);
          };
          float v = multiply(fetch);
          if (i == 0 && !cv.firstUsed())
            carry[j] = v;
          if (i == 1)
            v += carry[j];
          samples[j] = v;
        }
      }
      auto input = [&](int id) {
        return id >= CV::osc1 && id <= CV::osc4 ? oscillator[id - CV::osc1]
                                                : in[id];
      };
      float value = 0;
      if (quality != 1) {
        value = multiply(input);
        if (i == 0 && !cv.firstUsed())
          cascade = value;
        if (i == 1)
          value += cascade;
      }
      // Multiply once per source, then distribute before per-jack filtering.
      while (destinations) {
        int dest = std::countr_zero(destinations);
        destinations &= destinations - 1;
        if (quality > 0)
          for (int j = 0; j < 4; ++j)
            high[dest][j] += samples[j];
        sum[dest] += value;
        mask[dest] |= 1u << i;
      }
    }
    previous = in;
    active = connected;
    for (int i = 1; i < count; ++i) {
      auto &p = ports[i];
      if (!mask[i] && p.mix == 0)
        continue;
      float x = std::clamp(sum[i], -2.f, 2.f);
      if (quality > 0) {
        // Prime a new connection immediately. Otherwise the FIR delay
        // inserts a second abrupt step after the normal has begun fading.
        if (starting || mask[i] != p.mask)
          p.history.ring.fill(std::clamp(high[i][0], -2.f, 2.f));
        x = std::lerp(x, p.history.down(high[i], filter.kernel), quality);
      }
      p.dc += dcStep * (x - p.dc);
      x -= i <= noise ? (1.f - coupling) * p.dc : p.dc;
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
