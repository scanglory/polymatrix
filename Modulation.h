#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

// Main modulation follows the wheel. Both sources can also be patched directly.
struct Modulation {
  float wheel = 0, rateHz = 5, pitchCents = 35, filterOctaves = 0, pwm = 0;
  float auxHz = .5f, auxOctaves = 0;
  int mainShape = 0, auxShape = 0;
  float floorDepth = 0;
  float depth() const noexcept { return std::max(wheel, floorDepth); }
  int group = 0; // all, odd, even (front-panel oscillator numbers)
  bool syncHigh = false, sampleDue = true;
  bool unipolarSquare = false, extendAux = true;
  float heldNoise = 0;
  struct Output {
    float auxTri = 0, auxSquare = 0, sampleHold = 0;
    std::array<float, 4> cents{};
    float octaves = 0, width = 0, sine = 0, triangle = 0;
  };
  Output next(float dt, float alpha, float mainCV = 0, float auxCV = 0,
              bool sync = false, float noise = 0, bool sampleEdge = false) noexcept {
    if (sync && !syncHigh) {
      phase = 0;
      sampleDue = true;
      stairs = -1;
      if (mainShape == 5 || mainShape == 6)
        advanceRandom();
    }
    syncHigh = sync;
    if (sampleDue) {
      heldNoise = noise;
      sampleDue = false;
    }
    auto glide = [&](float &v, float target) {
      return v = first ? target : v + alpha * (target - v);
    };
    float speed = glide(speed1, std::clamp(rateHz, .07f, 1300.f));
    float slow = glide(speed2, std::clamp(auxHz, .07f, 520.f));
    if (mainCV)
      speed = std::clamp(speed * std::exp2(5 * mainCV), .07f, 1300.f);
    if (auxCV)
      slow = std::clamp(slow * std::exp2(5 * auxCV), .07f, extendAux ? 620.f : 520.f);
    float sine = std::sin(2 * std::numbers::pi * phase);
    float triangle = 1 - 4 * std::abs(auxPhase - .5);
    float rawTri = triangle, rawSquare = auxPhase < .5 ? 1.f : -1.f;
    if (auxShape)
      triangle = auxPhase < .5 ? 1.f : -1.f;
    if (sampleEdge)
      stairs = 1 - 4 * std::abs(phase - .5);
    fastMain = speed > 10;
    fastAux = slow > 10;
    switch (mainShape) {
    case 1:
      sine = 1 - 2 * phase;
      break;
    case 2:
      sine = 2 * phase - 1;
      break;
    case 3:
      sine = phase < .5 ? 1.f : (unipolarSquare ? 0.f : -1.f);
      break;
    case 4:
      sine = stairs;
      break;
    case 5:
      sine =
          previous + (nextRandom - previous) * phase * phase * (3 - 2 * phase);
      break;
    case 6:
      sine = nextRandom;
      break;
    default:
      break;
    }
    phase += dt * speed;
    auxPhase += dt * slow;
    if (phase >= 1) {
      --phase;
      advanceRandom();
      sampleDue = true;
    }
    if (auxPhase >= 1)
      --auxPhase;
    float depth = std::clamp(this->depth(), 0.f, 1.f);
    Output out;
    out.sampleHold = heldNoise;
    out.auxTri = rawTri;
    out.auxSquare = rawSquare;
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

  bool mainLight() const noexcept { return fastMain || phase < .28; }
  bool auxLight() const noexcept { return fastAux || auxPhase < .28; }
private:
  void advanceRandom() {
    seed = 1664525u * seed + 1013904223u;
    previous = nextRandom;
    nextRandom = float(seed >> 8) / 8388608.f - 1;
  }
  uint32_t seed = 0x42753ab1u;
  bool fastMain = false, fastAux = false;
  float previous = .28f, nextRandom = -.63f, stairs = -1;
  bool first = true;
  double phase = 0, auxPhase = 0;
  float speed1 = 0, speed2 = 0, cut = 0, auxCut = 0, width = 0;
  std::array<float, 4> pitch{};
};
