#pragma once
#include <algorithm>
#include <array>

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
    utility3
  };
  struct Utility {
    int source = dc, cv = dc, target = open;
    float amount = 0;
  };
  bool linkCutoff = true;
  std::array<Utility, 6> atten{};
  std::array<int, 6> audio{};
  std::array<int, 2> trigger{};
  bool firstToOsc = false;
  bool firstUsed() const noexcept {
    return firstToOsc || audio[0] != 0 || atten[0].target != open || trigger[0] == utility1 ||
           trigger[1] == utility1;
  }
  std::array<float, 6> output{};
  std::array<float, targetCount> values{};
  std::array<bool, targetCount> patched{};
  using Inputs = std::array<float, sourceCount>;
  void process(const Inputs &in, float alpha) noexcept {
    std::array<float, targetCount> sum{};
    patched.fill(false);

    for (int i = 0; i < 6; i++) {
      auto &u = atten[i];
      float amount =
          std::clamp(u.amount + (u.cv == dc ? 0.f : in[u.cv]), -1.f, 1.f);
      output[i] = in[u.source] * amount;
      if (i == 1 && !firstUsed())
        output[i] += output[0];
      if (u.target != open) {
        sum[u.target] += output[i];
        patched[u.target] = true;
      }
    }
    // Cutoff 2 inherits the combined first input until even a silent
    // cable occupies it. Apply before smoothing to avoid a second lag.
    if (linkCutoff && !patched[cut2])
      sum[cut2] = sum[cut1];
    // A patch on a later pitch input interrupts the preceding normalization.
    for (int t = pitch2; t <= pitch4; t++)
      if (!patched[t])
        sum[t] = sum[t - 1];
    for (int i = 1; i < targetCount; i++)
      values[i] += alpha * (std::clamp(sum[i], -1.f, 1.f) - values[i]);
  }
  bool high(int gate, const Inputs &in) const noexcept {
    switch (gate) {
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
      return output[gate - utility1] > .2875f;
    default:
      return false;
    }
  }
};
