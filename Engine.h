#pragma once
#include "Filter.h"
#include "Matrix.h"
#include "Modulation.h"
#include "StereoDelay.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

// One shared gate, filter pair and VCA. Construct/reset off the audio thread.
// Controls and MIDI are written by the render thread at sample boundaries.
struct Engine {
  Modulation mod;
  Matrix matrix;
  int candidate = 0, factor = 2, route = 2, wave = 0, count = 4;
  float cutoff = 2000, res = 0.3f, drive = 1, noise = 0, drift = 0, detune = 3,
        delay = 0, envAmount = 0;
  std::array<float, 4> cents{}, gain{1, 1, 1, 1};
  std::array<int, 4> oscillatorWave{-1, -1, -1,
                                    -1}; // -1 follows the global selector
  bool harmonicTop = true;
  int sourceFactor = 4; // oscillator and mixer, fixed per run
  float bendCents = 0;
  float res2 = -1;       // negative links filter 2 to filter 1
  float tracking = 0;    // octaves per octave, pivot A3, newest held note
  float spacing = 0.35f; // first cutoff offset in octaves
  float feedback = 0.45f, depthMs = 2.0f;
  float timeMs = 312, spacingMs = -77;
  bool pingPong = false, multiTrigger = false;
  bool resetPhase = false; // first note after complete release only

  struct ADSR {
    float attack, decay, sustain,
        release; // times in seconds, sustain normalized
    bool curved = false;
    float value = 0, step = 0;
    int remaining = 0;
    double multiplier = 0, accumulator = 0, destination = 0;
    // Normalized exponential reaches its exact endpoint at the stage time.
    void segment(float seconds, float dt, float end,
                 double curvature) noexcept {
      remaining = std::max(1, int(std::lround(seconds / dt)));
      multiplier = std::exp(-curvature / remaining);
      destination = value + (end - value) / (1 - std::exp(-curvature));
      accumulator = value;
    }
    enum Stage { idle, rise, fall, hold, tail } stage = idle;
    void start(float dt) noexcept {
      stage = rise;
      if (curved)
        segment(attack, dt, 1, 2);
      step = (1 - value) * dt / std::max(dt, attack);
    }
    void stop(float dt) noexcept {
      stage = tail;
      if (curved)
        segment(release, dt, 0, 5);
      step = value * dt / std::max(dt, release);
    }
    float next(float dt) noexcept {
      if (curved) {
        if (stage == hold)
          value += (sustain - value) * std::min(1.f, dt * 250.f);
        if (stage == idle || stage == hold)
          return value;
        accumulator = destination + (accumulator - destination) * multiplier;
        value = float(accumulator);
        if (--remaining == 0) {
          if (stage == rise) {
            value = 1;
            stage = fall;
            segment(decay, dt, sustain, 4);
          } else if (stage == fall) {
            value = sustain;
            stage = hold;
          } else {
            value = 0;
            stage = idle;
          }
        }
        return value;
      }
      switch (stage) {
      case rise:
        if ((value += step) >= 1) {
          value = 1;
          stage = fall;
        }
        break;
      case fall:
        if ((value -= (1 - sustain) * dt / std::max(dt, decay)) <= sustain) {
          value = sustain;
          stage = hold;
        }
        break;
      case tail:
        if ((value -= step) <= 0) {
          value = 0;
          stage = idle;
        }
        break;
      default:
        break;
      }
      return value;
    }
  };
  ADSR amp{0.008f, 0.15f, 0.76f, 0.18f}, contour{0.025f, 0.35f, 0.25f, 0.20f};

  explicit Engine(double sampleRate, float duty = 0.25f)
      : rate(static_cast<float>(sampleRate)), dt(1 / rate),
        alpha(1 - std::exp(-dt / 0.004f)), delayLine(rate) {
    pulseWidth = std::clamp(duty, 0.05f, 0.95f);
    for (int k = 1; k <= 40; ++k) {
      pulseSin[k] = std::sin(tau * k * pulseWidth);
      pulseCos[k] = std::cos(tau * k * pulseWidth);
    }
  }

  int voiceLimit() const noexcept { return voicesMode; }
  float duty() const noexcept { return pulseWidth; }
  const std::array<float, 4> &assignedPitches() const noexcept { return pitch; }
  void setVoices(int mode) noexcept {
    if (mode != 1 && mode != 2 && mode != 4)
      return;
    voicesMode = mode;
    if (held)
      assign();
  }
  void on(int midi) noexcept {
    if (midi < 0 || midi > 127)
      return;
    if (!held || multiTrigger) {
      if (resetPhase && amp.stage == ADSR::idle)
        phase = {};
      amp.start(dt);
      contour.start(dt);
    }
    erase(midi);
    notes[held++] = midi;
    assign();
  }
  void off(int midi) noexcept {
    if (!held)
      return;
    erase(midi);
    if (held)
      assign();
    else {
      amp.stop(dt);
      contour.stop(dt);
    }
  }

  std::array<float, 2> tick() noexcept {
    auto motion = mod.next(dt, alpha);
    float amplitude = amp.next(dt), shape = contour.next(dt);
    const auto &patch =
        matrix.process({motion.sine, motion.triangle, shape, amplitude,
                        mod.wheel, bendCents / 200.f},
                       alpha);
    for (int i = 0; i < 4; ++i)
      motion.cents[i] += 200 * patch[i];
    motion.width = std::clamp(motion.width + .09f * patch[4], -.09f, .09f);
    motion.octaves += 4 * patch[6];
    // Keep the decimation path fixed even when the moving edge crosses 20%.
    float duty = std::clamp(pulseWidth + motion.width, .05f, .95f);

    float spread = smooth(det, detune), wander = smooth(driftAmount, drift);
    for (int i = 0; i < 4; ++i) {
      int shapeIndex = oscillatorWave[i] < 0 ? wave : oscillatorWave[i];
      for (int j = 0; j < 5; ++j)
        smooth(blendWeights[i][j], j == shapeIndex ? 1.f : 0.f);
    }
    int os = sourceFactor == 8   ? 8
             : sourceFactor == 4 ? 4
             : sourceFactor == 2 ? 2
                                 : 1;
    std::array<float, 4> steps{};
    int n = std::clamp(count, 1, 4);
    for (int i = 0; i < 4; ++i) {
      // Independent slow pitch wander. Detune is the outer pair's offset in
      // cents.
      lfo[i] += dt * (0.13f + 0.057f * i);
      if (lfo[i] >= 1)
        lfo[i] -= 1;
      float offset = bendCents + cents[i] + motion.cents[i] +
                     (n == 1 ? 0 : spread * (2.f * i / (n - 1) - 1)) +
                     wander * std::sin(tau * lfo[i]);
      float hz = 440 * std::exp2((pitch[i] - 69 + offset * 0.01f) / 12);
      steps[i] = smooth(increment[i], std::clamp(hz * dt, 1e-7f, 0.45f)) / os;
      smooth(level[i], i < n ? gain[i] : 0.f);
    }
    seed = 1664525u * seed + 1013904223u;
    const float noiseSample =
        smooth(hiss, noise) * (float(seed >> 8) / 8388608.f - 1);
    const float inputGain =
        0.34f * smooth(pre, drive) * std::exp2(3 * patch[5]);
    auto source = [&]() noexcept {
      float sum = noiseSample;
      for (int i = 0; i < 4; ++i) {
        float inc = steps[i];
        float p = static_cast<float>(phase[i]),
              q = p < 0.5f ? p + 0.5f : p - 0.5f;
        float edge = blep(p, inc);
        float saw = 2 * p - 1 - edge;
        float square = (p < 0.5f ? 1.f : -1.f) + edge - blep(q, inc);
        float tri = 1 - 4 * std::abs(p - 0.5f) +
                    4 * inc * (blamp(p, inc) - blamp(q, inc));
        float late = p < duty ? p + (1 - duty) : p - duty;
        float pulse =
            2 * ((p < duty ? 1.f : 0.f) - duty) + edge - blep(late, inc);
        const auto &weights = blendWeights[i];
        float signal = weights[0] * saw + weights[1] * square +
                       weights[2] * tri + weights[3] * std::sin(tau * p) +
                       weights[4] * pulse;
        // Crossfade to a finite Fourier series with a lower crossover for
        // narrow pulses. Taper partials before Nyquist to avoid steps during
        // pitch bends.
        float step = inc * os;
        float start = pulseWidth < 0.2f ? 0.0125f : 0.025f;
        if (harmonicTop && step > start && level[i] != 0) {
          float blend = std::min(1.f, (step - start) * (2.5f / start));
          signal =
              std::lerp(signal, partialSum(p, step, tri, duty, weights), blend);
        }
        sum += signal * level[i];
        phase[i] += inc;
        if (phase[i] >= 1)
          phase[i] -= 1;
      }
      return std::tanh(sum * inputGain);
    };
    auto pair = [&]() noexcept {
      float a = source();
      return sourceInner.down(a, source());
    };
    auto four = [&]() noexcept {
      float a = pair();
      return sourceMiddle.down(a, pair());
    };
    float x;
    if (os == 8) {
      float a = four();
      x = pulseWidth < 0.2f ? guard.down(a, four())
                            : sourceOuter.down(a, four());
    } else if (os == 4) {
      float a = pair();
      x = pulseWidth < 0.2f ? guard.down(a, pair())
                            : sourceOuter.down(a, pair());
    } else if (os == 2)
      x = pair();
    else
      x = source();
    float f = smooth(freq, cutoff) *
              std::exp2(shape * smooth(amount, envAmount) + motion.octaves);
    f *= std::exp2(
        smooth(trackOctaves,
               (trackingNote - 57) * std::clamp(tracking, 0.f, 1.f) / 12));
    float g = f;
    f *= std::exp2(smooth(space, spacing) + 3 * patch[7]);
    float r = std::clamp(smooth(peak, res) + patch[8], 0.f, 1.f);
    float r2 =
        std::clamp(smooth(peak2, res2 < 0 ? res : res2) + patch[9], 0.f, 1.f);
    float a = left.tick(x, std::clamp(f, 20.f, rate * 0.44f), r, rate,
                        candidate, factor, route != 2);
    float b = right.tick(route == 0 ? a : x, std::clamp(g, 20.f, rate * 0.44f),
                         r2, rate, candidate, factor);
    if (route == 0)
      a = b;
    // Identical oversampling on both branches gives matched FIR delay.
    if (route == 1)
      a = b = (a + b) * 0.5f;
    std::array<float, 2> out{a * amplitude, b * amplitude};
    delayLine.process(out, delay + patch[10], feedback + patch[11], depthMs,
                      timeMs, spacingMs, pingPong);
    first = false;
    return out;
  }

private:
  static constexpr float tau = 2 * std::numbers::pi_v<float>;
  const float rate, dt, alpha;
  float pulseWidth;
  std::array<float, 41> pulseSin{}, pulseCos{};
  bool first = true;
  float smooth(float &state, float target) const noexcept {
    return state = first ? target : state + alpha * (target - state);
  }
  float partialSum(float phase01, float step, float tri, float duty,
                   const std::array<float, 5> &weights) const noexcept {
    float s = std::sin(tau * phase01), c = std::cos(tau * phase01);
    float sn = s, cn = c, y = weights[3] * s + weights[2] * tri;
    const bool moving = duty != pulseWidth && weights[4] != 0;
    float ds = moving ? std::sin(tau * duty) : 0.f,
          dc = moving ? std::cos(tau * duty) : 1.f;
    float sk = ds, ck = dc;
    for (int k = 1; k <= 40 && k * step < 0.49f; ++k) {
      float a = 2 / (tau * k);
      float term = -2 * a * weights[0] * sn;
      if (k % 2)
        term += 4 * a * weights[1] * sn;
      if (moving) {
        term += 2 * a * weights[4] * (sk * cn + (1 - ck) * sn);
        float next = sk * dc + ck * ds;
        ck = ck * dc - sk * ds;
        sk = next;
      } else
        term +=
            2 * a * weights[4] * (pulseSin[k] * cn + (1 - pulseCos[k]) * sn);
      y += term * std::clamp((0.49f - k * step) * 25, 0.f, 1.f);
      float next = sn * c + cn * s;
      cn = cn * c - sn * s;
      sn = next;
    }
    return y;
  }
  static float blep(float p, float h) noexcept {
    if (p < h) {
      float t = 1 - p / h;
      return -t * t;
    }
    if (p > 1 - h) {
      float t = 1 + (p - 1) / h;
      return t * t;
    }
    return 0;
  }
  static float blamp(float p, float h) noexcept {
    float d = std::min(p, 1 - p);
    if (d >= h)
      return 0;
    float t = 1 - d / h;
    return t * t * t / 3;
  }
  std::array<int, 128> notes{};
  int held = 0, voicesMode = 4;
  void erase(int midi) noexcept {
    for (int i = 0; i < held; ++i)
      if (notes[i] == midi) {
        for (int j = i + 1; j < held; ++j)
          notes[j - 1] = notes[j];
        --held;
        return;
      }
  }
  void assign() noexcept {
    // Last-note priority, duplicate active pitches across spare oscillators.
    trackingNote = notes[held - 1];
    int voices = std::min({held, voicesMode, std::clamp(count, 1, 4)});
    for (int i = 0; i < 4; ++i) {
      int slot = voicesMode == 2 && voices == 2 ? i / 2 : i % voices;
      pitch[i] = notes[held - voices + slot];
      if (amp.value == 0)
        increment[i] = 440 * dt * std::exp2((pitch[i] - 69) / 12);
    }
  }
  std::array<float, 4> pitch{69, 69, 69, 69}, increment{}, lfo{}, level{};
  std::array<std::array<float, 5>, 4> blendWeights{};
  std::array<double, 4> phase{};
  std::uint32_t seed = 0x217ac45u;
  float freq = 0, peak = 0, pre = 0, amount = 0, space = 0, det = 0,
        driftAmount = 0, hiss = 0;
  // Final 2:1 low-pass for the narrow-duty experiment. A guard band
  // keeps mixer products away from Nyquist before nonlinear filtering.
  struct Guard {
    static constexpr int size = 95;
    float history[size]{}, coeff[size]{};
    int pos = 0;
    Guard() {
      double total = 0;
      for (int i = 0; i < size; ++i) {
        int d = i - size / 2;
        double w = 0.42 -
                   0.5 * std::cos(2 * std::numbers::pi * i / (size - 1)) +
                   0.08 * std::cos(4 * std::numbers::pi * i / (size - 1));
        coeff[i] = d ? float(w * std::sin(0.39 * std::numbers::pi * d) /
                             (std::numbers::pi * d))
                     : 0.39f;
        total += coeff[i];
      }
      for (auto &v : coeff)
        v /= total;
    }
    float down(float a, float b) noexcept {
      history[pos] = a;
      pos = (pos + 1) % size;
      history[pos] = b;
      pos = (pos + 1) % size;
      float y = 0;
      for (int i = 0; i < size; ++i)
        y += coeff[i] * history[(pos + i) % size];
      return y;
    }
  } guard;
  Decimator sourceInner, sourceMiddle, sourceOuter;
  Filter left{}, right{};
  int trackingNote = 57;
  float trackOctaves = 0, peak2 = 0;
  StereoDelay delayLine;
};
