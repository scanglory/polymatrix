#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

// Free-running control sources. The main sine follows the modulation wheel.
// The auxiliary triangle controls cutoff independently.
struct Modulation {
  float wheel = 0, rateHz = 5, pitchCents = 35, filterOctaves = 0, pwm = 0;
  float auxHz = .5f, auxOctaves = 0;
  int group = 0; // all, odd, even (front-panel oscillator numbers)
  struct Output {
    std::array<float, 4> cents{};
    float octaves = 0, width = 0, sine = 0, triangle = 0;
  };
  Output next(float dt, float alpha) noexcept {
    auto glide = [&](float &v, float target) {
      return v = first ? target : v + alpha * (target - v);
    };
    float speed = glide(speed1, std::clamp(rateHz, .07f, 20.f));
    float slow = glide(speed2, std::clamp(auxHz, .07f, 20.f));
    float sine = std::sin(2 * std::numbers::pi * phase);
    float triangle = 1 - 4 * std::abs(auxPhase - .5);
    phase += dt * speed;
    auxPhase += dt * slow;
    if (phase >= 1)
      --phase;
    if (auxPhase >= 1)
      --auxPhase;
    float depth = std::clamp(wheel, 0.f, 1.f);
    Output out;
    out.sine = sine;
    out.triangle = triangle;
    for (int i = 0; i < 4; ++i) {
      bool selected = group == 0 || group == 1 + i % 2;
      out.cents[i] =
          sine *
          glide(pitch[i],
                selected ? depth * std::clamp(pitchCents, 0.f, 200.f) : 0.f);
    }
    out.octaves =
        sine * glide(cut, depth * std::clamp(filterOctaves, -4.f, 4.f)) +
        triangle * glide(auxCut, std::clamp(auxOctaves, -4.f, 4.f));
    out.width = sine * glide(width, depth * std::clamp(pwm, 0.f, .09f));
    first = false;
    return out;
  }

private:
  bool first = true;
  double phase = 0, auxPhase = 0;
  float speed1 = 0, speed2 = 0, cut = 0, auxCut = 0, width = 0;
  std::array<float, 4> pitch{};
};
