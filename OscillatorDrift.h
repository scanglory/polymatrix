#pragma once
#include <array>
#include <cmath>
#include <cstdint>

// Free-running pitch motion in units of the Drift knob. One slow component
// moves all four oscillators, while two local components change beat rates.
// Control ticks use a private random stream, independent of note and noise RNGs.
class OscillatorDrift {
  struct Lag {
    float a=0, b=0;
    float push(float noise,float amount) noexcept {
      a+=amount*(noise-a);
      b+=amount*(a-b);
      return b;
    }
  };
  Lag shared;
  std::array<Lag,4> slow{},fast{};
  std::array<float,4> previous{},next{};
  uint32_t seed=0x7d13bf25u;
  double phase=0;
  float noise() noexcept {
    seed^=seed<<13;
    seed^=seed>>17;
    seed^=seed<<5;
    return float(seed>>8)*(1.f/8388608.f)-1.f;
  }
  void advance() noexcept {
    previous=next;
    const float room=shared.push(noise(),.012f)*10.f;
    for(int i=0;i<4;++i) {
      float x=room + slow[i].push(noise(),.035f)*10.f
                   + fast[i].push(noise(),.16f)*.85f;
      next[i]=x/std::sqrt(1.f+x*x);
    }
  }
public:
  OscillatorDrift() noexcept {
    // Start with settled filters even for the first note in a new instance.
    for(int i=0;i<768;++i) advance();
  }
  void tick(float rate) noexcept {
    phase+=32;
    if(phase>=rate) {
      phase-=rate;
      advance();
    }
  }
  float value(int i,float rate) const noexcept {
    return std::lerp(previous[i],next[i],float(phase/rate));
  }
};
