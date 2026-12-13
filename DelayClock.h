#pragma once
#include <algorithm>
#include <array>
#include <cmath>

struct DelayClock {
  static constexpr float beats[]{0, .25f, 1.f / 3, .5f, .75f, 1, 1.5f};
  int source = 0, division = 0, left = 0, cvMode = 0;
  static constexpr int tapped = 4;
  bool extended = false;
  float quarter = 0;
  static constexpr int firstRow = 5;
  float rowSignal = 0;
  bool external() const noexcept { return source == 2 || source == 3 || source >= firstRow; }
  float maximum() const noexcept {
    return extended || (synced && source != 0) ? 3000.f : 780.f;
  }
  std::array<float, 2> base{};
  // External input is a normalized host signal. One pulse per quarter.
  void pulse(float rate, const std::array<float, 2> &in) {
    int channel = division && external() ? source : 0;
    if (channel != previous) {
      high = armed = false;
      elapsed = 0;
      measured = 0;
      previous = channel;
    }
    if (!channel)
      return;
    ++elapsed;
    float v = channel >= firstRow ? rowSignal : in[channel - 2];
    if (v < .18f)
      high = false;
    if (!high && v > .36f) {
      high = true;
      if (!armed || elapsed >= .06f * rate) {
        if (armed)
          measured = 1000.f * elapsed / rate;
        elapsed = 0;
        armed = true;
      }
    }
    if (elapsed > 4 * rate) {
      measured = 0;
      armed = false;
      elapsed = 0;
    }
  }
  std::array<float, 2> tick(float rate, const std::array<float, 2> &in,
                            float ms, float spacing, std::array<float, 2> cv,
                            float arpQuarter = 0) {
    pulse(rate, in);
    float beat = external() ? measured
                 : source == 1 && arpQuarter > 0 ? arpQuarter : quarter;
    bool locked = division && beat > 0;
    synced = locked;
    float limit = maximum();
    auto clip = [&](float t) { return std::clamp(t, 35.f, limit); };
    float right = locked ? clip(beat * beats[division]) : ms;
    base = {locked && left ? clip(beat * beats[left]) : clip(right + spacing),
            right};
    auto result = base;
    for (int i = 0; i < 2; i++) {
      float bend = std::clamp(cv[i], -1.f, 1.f);
      int index = i == 0 && left ? left : division;
      if (locked && cvMode == 1)
        result[i] = clip(base[i] * (1 + .33f * bend));
      else if (locked && cvMode == 2) {
        int shifted = std::clamp(index + int(std::round(5 * bend)), 1, 6);
        result[i] = clip(beat * beats[shifted] + (!i && !left ? spacing : 0));
      } else {
        // Preserve legacy order of spacing, modulation and limiting.
        result[i] = clip((!i && !(locked && left) ? right + spacing : base[i]) +
                         (extended && !locked && cv[i] > 0 ? 2220.f : 300.f) * cv[i]);
      }
    }
    if (extended) base = result; // Display modulated targets in long mode.
    return result;
  }
  bool synced = false;

private:
  int previous = 0, elapsed = 0;
  float measured = 0;
  bool high = false, armed = false;
};
