#pragma once
#include "BucketDelay.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <vector>

// Modes 0–2 use the original fractional line. Modes 3–4 clock a
// separate bucket line per side with a shared feedback routing stage.
class StereoDelay {
  const float rate, alpha;
  std::vector<std::array<float, 2>> line;
  std::array<BucketDelay, 2> buckets;
  std::array<float, 2> bucketMix{}, bucketOut{}, wetTap{};
  bool running = false, cold = false;
  int write = 0;
  float phase = 0, wet = 0, regen = 0, regen2 = 0, depth = 0, cross = 0;
  std::array<float, 2> time{}, pole1{}, pole2{};
  bool first = true;
  float blend = 0, dark = 0;
  std::array<float, 2> dc{};
  float slew(float &v, float target) const noexcept {
    return v = first ? target : v + alpha * (target - v);
  }

public:
  std::array<float, 2> taps() const noexcept { return wetTap; }
  explicit StereoDelay(float hz)
      : rate(hz), alpha(1 - std::exp(-1 / (hz * .02f))),
        line(int(hz * 3.f) + 4), buckets{BucketDelay(hz), BucketDelay(hz)} {}
  void process(std::array<float, 2> &out, float mix, float feedback,
               float depthMs, float timeMs, float spacingMs, bool pingPong,
               const std::array<float, 2> *send = nullptr,
               std::array<float, 2> offset = {}, std::optional<float> fb2 = {},
               int circuit = 0, float limit = 780.f) noexcept {
    constexpr float tau = 2 * std::numbers::pi_v<float>;
    phase += .37f / rate;
    if (phase >= 1)
      phase -= 1;
    float swing =
        std::sin(tau * phase) * slew(depth, std::clamp(depthMs, 0.f, 10.f));
    slew(wet, std::clamp(mix, 0.f, 1.f));
    slew(blend, circuit ? 1.f : 0.f);
    slew(dark, circuit == 2 || circuit == 4 ? 1.f : 0.f);
    const bool clocked = circuit >= 3;
    if (clocked && !running) {
      running = true;
      cold = first;
    }
    std::array<float, 2> milliseconds{};
    auto gain = [&](float v) {
      return circuit ? std::clamp(v * 1.55f, -1.35f, 1.35f)
                     : std::clamp(v, -.92f, .92f);
    };
    slew(regen, gain(feedback));
    slew(regen2, gain(fb2.value_or(feedback)));
    slew(cross, pingPong ? 1.f : 0.f);
    int size = int(line.size());
    for (int i = 0; i < 2; ++i) {
      float target =
          std::clamp(timeMs + (i ? 0 : spacingMs) + offset[i], 35.f, limit);
      if (first)
        time[i] = target;
      // Bound read-head velocity during abrupt time changes.
      time[i] +=
          std::clamp(alpha * (target - time[i]), -500.f / rate, 500.f / rate);
      float ms = std::clamp(time[i] + (i ? -swing : swing), 35.f,
                            std::max(time[i], limit));
      milliseconds[i] = ms;
      double pos = write - double(rate) * ms / 1000.0;
      if (pos < 0)
        pos += size;
      if (pos >= size)
        pos = 0;
      int j = int(pos);
      float tap =
          std::lerp(line[j][i], line[j + 1 == size ? 0 : j + 1][i], pos - j);
      float hz = std::clamp(1500000.f / ms, 1900.f, 10000.f);
      hz *= 1.f - .62f * dark;
      float a = 1 - std::exp(-tau * hz / rate);
      pole1[i] += a * (tap - pole1[i]);
      pole2[i] += a * (pole1[i] - pole2[i]);
      // Keep the old echoes while a newly engaged line fills. A fresh
      // instance starts entirely on the chosen circuit, including silence.
      const float targetMix = clocked && (cold || buckets[i].ready()) ? 1.f : 0.f;
      float amount = slew(bucketMix[i], targetMix);
      if (std::abs(amount - targetMix) < .00005f)
        amount = bucketMix[i] = targetMix;
      wetTap[i] = amount == 0 ? pole2[i] : std::lerp(pole2[i], bucketOut[i], amount);
    }
    for (int i = 0; i < 2; ++i) {
      float loop = std::lerp(wetTap[i], wetTap[1 - i], cross);
      // AC coupling prevents the driven feedback loop settling to a DC rail.
      dc[i] += (tau * 18.f / rate) * (loop - dc[i]);
      loop -= blend * dc[i];
      const float input = (send ? (*send)[i] : out[i]) + (i ? regen2 : regen) * loop;
      line[write][i] = std::tanh(input);
      if (running)
        bucketOut[i] = buckets[i].tick(input, milliseconds[i], rate, dark);
      out[i] *= 1 - wet * blend;
      out[i] += wet * wetTap[i];
    }
    if (running && !clocked && bucketMix[0] == 0 && bucketMix[1] == 0) {
      for (auto &side : buckets) side.stop();
      bucketOut = {};
      running = false;
    }
    first = false;
    if (++write == size)
      write = 0;
  }
};
