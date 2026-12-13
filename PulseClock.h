#pragma once
#include <algorithm>
#include <cmath>

// One pulse is exactly 1/ppqn quarters. Interpolate within a pulse only.
// At each new edge reconcile the remainder, so rounding never moves the grid.
struct PulseClock {
  static constexpr int resolutions[]{0,1,2,3,4,5,6,7,8,9,10,11,12,24,48};
  int channel = 0, ppqn = 0, elapsed = 0, period = 0;
  bool armed = false, odd = false;
  double phase = 0, interpolated = 0, hz = 0, gateHz = 0;

  bool select(int input, int resolution) {
    if (channel == input && ppqn == resolution)
      return false;
    *this = {};
    channel = input;
    ppqn = resolution;
    return true;
  }
  double quarterMs(double rate) const {
    return 1000. * period * ppqn / rate;
  }
  bool tick(bool edge, double rate, double beats, double swing, double inputBeats = 1.) {
    if (armed && ++elapsed > (period ? 2 * period : 4 * rate)) {
      armed = false;
      period = 0;
      hz = gateHz = 0;
    }
    if (!armed) {
      if (!edge)
        return false;
      armed = true;
      elapsed = 0;
      interpolated = phase = 0;
      odd = false;
      return true;
    }
    if (edge) {
      // Ignore chatter above 600 BPM without changing the pulse origin.
      if (elapsed * ppqn < .1 * rate * inputBeats)
        edge = false;
    }
    double progress;
    if (edge) {
      period = elapsed;
      elapsed = 0;
      progress = 1.;
    } else {
      if (!period || elapsed >= period)
        return false;
      progress = double(elapsed) / period;
    }
    const double steps = 1. / (ppqn * beats);
    hz = rate * steps / period;
    phase += (progress - interpolated) * steps;
    interpolated = edge ? 0. : progress;
    double duration = 2 * (odd ? 1. - swing : swing);
    bool trigger = phase >= duration - 1.e-9;
    // During acquisition or a large tempo change skip missed subdivisions.
    while (phase >= duration - 1.e-9) {
      phase = std::max(0., phase - duration);
      odd = !odd;
      duration = 2 * (odd ? 1. - swing : swing);
    }
    gateHz = hz / duration;
    return trigger;
  }
};
