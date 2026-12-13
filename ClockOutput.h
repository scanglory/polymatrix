#pragma once
#include "PulseClock.h"

// Master pulses have their own subdivision. Swing is applied to notes only.
// The optional host pair carries identical positive pulses on both sides.
struct ClockOutput {
  int ppqn = 4;
  bool continuous = false;
  bool high = false;

  bool tick(double rate, double quartersHz, bool playing, bool reset,
            int input, int inputPPQN, bool edge, double stepBeats) noexcept {
    const bool change = resolution != ppqn ||
                        follower.channel != input ||
                        inputResolution != inputPPQN;
    if (change) {
      inputResolution = inputPPQN;
      follower = {};
      follower.select(input, inputPPQN ? inputPPQN : 1);
      resolution = ppqn;
      remaining = 0;
    }
    bool pulse;
    if (input) {
      // In step-advance mode each received edge spans the selected note value.
      // Reuse the same input acquisition and timeout policy as the sequencer.
      pulse = follower.tick(edge, rate,
                            inputPPQN ? 1. / ppqn : 1. / (stepBeats * ppqn),
                            .5, inputPPQN ? 1. : stepBeats);
      quartersHz = follower.period
          ? rate * (inputPPQN ? 1. / inputPPQN : stepBeats) / follower.period
          : 0.;
      phase = 1;
    } else {
      if (reset || change)
        phase = 1;
      pulse = phase >= 1. - 1.e-10;
      if (pulse)
        phase = std::max(0., phase - 1.);
      phase += quartersHz * ppqn / rate;
    }
    if (!continuous && !playing)
      remaining = 0;
    else if (pulse) {
      // Leave a low interval even at 48 PPQN and high tempo.
      int width = std::max(1, int(std::round(.002 * rate)));
      if (quartersHz > 0.)
        width = std::min(width, std::max(1, int(.5 * rate / (quartersHz * ppqn))));
      remaining = width;
    }
    high = remaining > 0;
    if (high)
      --remaining;
    return pulse && (continuous || playing);
  }

private:
  PulseClock follower;
  int inputResolution = -1, resolution = 0, remaining = 0;
  double phase = 1;
};
