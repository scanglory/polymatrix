#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <vector>

// Fractional delay with a time-dependent bandwidth proxy. No clock simulation.
class StereoDelay {
  const float rate, alpha;
  std::vector<std::array<float, 2>> line;
  int write = 0;
  float phase = 0, wet = 0, regen = 0, regen2 = 0, depth = 0, cross = 0;
  std::array<float, 2> time{}, pole1{}, pole2{};
  bool first = true;
  float slew(float &v, float target) const noexcept {
    return v = first ? target : v + alpha * (target - v);
  }

public:
  std::array<float, 2> taps() const noexcept { return pole2; }
  explicit StereoDelay(float hz)
      : rate(hz), alpha(1 - std::exp(-1 / (hz * .02f))),
        line(int(hz * .8f) + 4) {}
  void process(std::array<float, 2> &out, float mix, float feedback,
               float depthMs, float timeMs, float spacingMs, bool pingPong,
               const std::array<float, 2> *send = nullptr,
               std::array<float, 2> offset = {},
               std::optional<float> fb2 = {}) noexcept {
    constexpr float tau = 2 * std::numbers::pi_v<float>;
    phase += .37f / rate;
    if (phase >= 1)
      phase -= 1;
    float swing =
        std::sin(tau * phase) * slew(depth, std::clamp(depthMs, 0.f, 10.f));
    slew(wet, std::clamp(mix, 0.f, 1.f));
    slew(regen, std::clamp(feedback, -.92f, .92f));
    slew(regen2, std::clamp(fb2.value_or(feedback), -.92f, .92f));
    slew(cross, pingPong ? 1.f : 0.f);
    int size = int(line.size());
    for (int i = 0; i < 2; ++i) {
      float target =
          std::clamp(timeMs + (i ? 0 : spacingMs) + offset[i], 35.f, 780.f);
      if (first)
        time[i] = target;
      // Bound read-head velocity during abrupt time changes.
      time[i] +=
          std::clamp(alpha * (target - time[i]), -500.f / rate, 500.f / rate);
      float ms = std::clamp(time[i] + (i ? -swing : swing), 35.f, 780.f);
      double pos = write - double(rate) * ms / 1000.0;
      if (pos < 0)
        pos += size;
      if (pos >= size)
        pos = 0;
      int j = int(pos);
      float tap =
          std::lerp(line[j][i], line[j + 1 == size ? 0 : j + 1][i], pos - j);
      float hz = std::clamp(1500000.f / ms, 1900.f, 10000.f);
      float a = 1 - std::exp(-tau * hz / rate);
      pole1[i] += a * (tap - pole1[i]);
      pole2[i] += a * (pole1[i] - pole2[i]);
    }
    for (int i = 0; i < 2; ++i) {
      float loop = std::lerp(pole2[i], pole2[1 - i], cross);
      line[write][i] =
          std::tanh((send ? (*send)[i] : out[i]) + (i ? regen2 : regen) * loop);
      out[i] += wet * pole2[i];
    }
    first = false;
    if (++write == size)
      write = 0;
  }
};
