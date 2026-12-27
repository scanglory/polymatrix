#pragma once
#include <algorithm>
#include <array>
#include <bit>

// Unit control signals. Audio sources and envelope levels are sampled before
// the next frame to keep patched control loops causal.
struct ControlVoltage {
  enum Source {
    dc,
    mainLfo,
    auxLfo,
    filterEG,
    ampEG,
    filterEnd,
    ampEnd,
    keyboard,
    wheel,
    velocity,
    pressure,
    externalL,
    externalR,
    osc1,
    osc2,
    osc3,
    osc4,
    noise,
    keyPitch,
    sampleHold,
    auxTriangle,
    auxSquare,
    stepVelocity,
    stepPitch,
    stepGate,
    stepClock,
    pedal,
    mixerReturn,
    filterReturn1,
    filterReturn2,
    delayReturn1,
    delayReturn2,
    mainReturnL,
    mainReturnR,
    clockPulse,
    rowOut1, rowOut2, rowOut3, rowOut4, rowOut5, rowOut6,
    sourceCount
  };
  enum Target {
    open,
    cut1,
    cut2,
    envAmount,
    vca1,
    vca2,
    time1,
    time2,
    feedback,
    feedback2,
    mix,
    pitch1,
    pitch2,
    pitch3,
    pitch4,
    mainRate,
    auxRate,
    arpRate,
    targetCount
  };
  enum Gate {
    keys,
    unplugged,
    fromFilterEnd,
    fromAmpEnd,
    fromMain,
    fromAux,
    fromL,
    fromR,
    utility1,
    utility2,
    utility3,
    route1,
    route2,
    route3,
    multFilter, multAmp
  };
  struct Utility {
    int source = dc, cv = dc, target = open;
    float amount = 0;
  };
  bool linkCutoff = true;
  std::array<Utility, 6> atten{};
  std::array<int, 6> audio{};
  std::array<int, 2> trigger{};
  // Socket IDs are append-only host choices. Compile them once per block.
  // Six sources, then CV destinations, then audio destinations.
  static constexpr int rows = 6, audioBase = rows + targetCount - 1;
  static constexpr int waveBase = audioBase + 11;
  static constexpr int gateBase = waveBase + 8;
  static constexpr int timingBase = gateBase + 2;
  struct Mult {
    std::array<unsigned, 5> timing{}; // LFO sync, clock, reset, run, delay sync
    std::array<unsigned, 2> gates{}; // Each connected row contributes once.
    std::array<unsigned, 8> wave{}; // FM/PWM jack -> unique source rows
    std::array<unsigned, rows> cv{}, audio{};
    bool tapped = false;
  } mult;
  void connectMults(const std::array<int, 8> &sockets) noexcept {
    mult = {};
    for (int group : {0, 4}) {
      unsigned sources = 0, control = 0, sound = 0, wave = 0, gates = 0, timing = 0;
      for (int j = group; j < group + 4; ++j) {
        int id = sockets[j];
        if (id <= 0)
          continue;
        if (id <= rows)
          sources |= 1u << (id - 1);
        else if (id <= audioBase)
          control |= 1u << (id - rows);
        else if (id <= waveBase)
          sound |= 1u << (id - audioBase);
        else if (id <= gateBase)
          wave |= 1u << (id - waveBase - 1);
        else if (id <= timingBase)
          gates |= 1u << (id - gateBase - 1);
        else if (id <= timingBase + 5)
          timing |= 1u << (id - timingBase - 1);
      }
      while (timing) {
        mult.timing[std::countr_zero(timing)] |= sources;
        timing &= timing - 1;
      }
      for (int i=0; i<2; ++i)
        if (gates & (1u<<i))
          mult.gates[i] |= sources;
      while (wave) {
        mult.wave[std::countr_zero(wave)] |= sources;
        wave &= wave - 1;
      }
      mult.tapped |= (sources & 1u) != 0;
      for (int i = 0; i < rows; ++i)
        if (sources & (1u << i)) {
          mult.cv[i] |= control;
          mult.audio[i] |= sound;
        }
    }
  }
  // Keep the direct row IDs intact. A summed input carries its source mask
  // so changing the wiring invalidates the clock's previous period.
  int timingSource(int index, int base, int fallback) const noexcept {
    unsigned mask = mult.timing[index];
    return mask ? base + rows + int(mask) : fallback;
  }
  float timingSignal(int offset) const noexcept {
    if (offset < rows) return output[offset];
    float sum = 0;
    for (unsigned mask = unsigned(offset - rows); mask; mask &= mask - 1)
      sum += output[std::countr_zero(mask)];
    return sum;
  }
  unsigned audioMask(int i) const noexcept {
    return mult.audio[i] | (audio[i] ? 1u << audio[i] : 0u);
  }
  int gateFor(int i) const noexcept {
    return cableGate[i] ? cableBase + cableGate[i] : mult.gates[i] ? multFilter+i : trigger[i];
  }
  float gateSum(int i, bool excludeOwnEnd=false) const noexcept {
    float sum=0;
    for (unsigned mask=mult.gates[i]; mask; mask &= mask-1) {
      int row=std::countr_zero(mask);
      if (!excludeOwnEnd || atten[row].source!=filterEnd+i)
        sum+=output[row];
    }
    return sum;
  }
  bool firstToOsc = false, firstToClock = false;
  // Panel cables. Each target hears one source at full scale, unsmoothed, so
  // oscillators can modulate at audio rate. Zero is an empty socket.
  std::array<int, targetCount> cable{};
  std::array<int, 2> cableGate{};
  bool cabled = false, firstCabled = false;
  static constexpr int cableBase = multAmp + 1;
  // Attenuator outputs for the sockets, with the knob smoothed.
  std::array<float, 6> level{}, tap{};
  bool firstUsed() const noexcept {
    if (firstCabled)
      return true;
    for (const auto &row : atten)
      if (row.source == rowOut1 || row.cv == rowOut1)
        return true;
    return mult.tapped || firstToOsc || firstToClock || audio[0] != 0 || atten[0].target != open || gateFor(0) == utility1 ||
           gateFor(1) == utility1;
  }
  std::array<float, 6> output{};
  std::array<float, targetCount> values{}, slew{};
  std::array<bool, targetCount> patched{};
  using Inputs = std::array<float, sourceCount>;
  float wire(int source, const Inputs &in) const noexcept {
    return source >= rowOut1 ? tap[source - rowOut1] : in[source];
  }
  void process(const Inputs &in, float alpha) noexcept {
    std::array<float, targetCount> sum{}, direct{};
    patched.fill(false);
    if (cabled)
      for (int i = 0; i < 6; ++i) {
        auto &u = atten[i];
        level[i] += alpha * (u.amount - level[i]);
        tap[i] = in[u.source] * std::clamp(level[i] + (u.cv == dc ? 0.f : in[u.cv]), -1.f, 1.f);
        if (i == 1 && !firstUsed())
          tap[1] += tap[0];
      }

    for (int i = 0; i < 6; i++) {
      auto &u = atten[i];
      float amount =
          std::clamp(u.amount + (u.cv == dc ? 0.f : in[u.cv]), -1.f, 1.f);
      output[i] = in[u.source] * amount;
      if (i == 1 && !firstUsed())
        output[i] += output[0];
      unsigned mask = mult.cv[i] | (u.target ? 1u << u.target : 0u);
      while (mask) {
        int target = std::countr_zero(mask);
        mask &= mask - 1;
        sum[target] += output[i];
        patched[target] = true;
      }
    }
    if (cabled)
      for (int t = 1; t < targetCount; ++t)
        if (cable[t]) {
          direct[t] = std::clamp(wire(cable[t], in), -1.f, 1.f);
          patched[t] = true;
        }
    // Cutoff 2 inherits the combined first input until even a silent
    // cable occupies it. Apply before smoothing to avoid a second lag.
    if (linkCutoff && !patched[cut2]) {
      sum[cut2] = sum[cut1];
      direct[cut2] = direct[cut1];
    }
    // A patch on a later pitch input interrupts the preceding normalization.
    for (int t = pitch2; t <= pitch4; t++)
      if (!patched[t]) {
        sum[t] = sum[t - 1];
        direct[t] = direct[t - 1];
      }
    for (int i = 1; i < targetCount; i++) {
      slew[i] += alpha * (std::clamp(sum[i], -1.f, 1.f) - slew[i]);
      values[i] = slew[i] + direct[i];
    }
  }
  bool high(int gate, const Inputs &in) const noexcept {
    switch (gate) {
    case multFilter:
    case multAmp:
      return gateSum(gate-multFilter) > .2875f;
    case fromFilterEnd:
      return in[filterEnd] > 0;
    case fromAmpEnd:
      return in[ampEnd] > 0;
    case fromMain:
      return in[mainLfo] > .46f;
    case fromAux:
      return in[auxLfo] > .46f;
    case fromL:
      return in[externalL] > .2875f;
    case fromR:
      return in[externalR] > .2875f;
    case utility1:
    case utility2:
    case utility3:
    case route1:
    case route2:
    case route3:
      return output[gate - utility1] > .2875f;
    default:
      return gate > cableBase && wire(gate - cableBase, in) > .2875f;
    }
  }
};
