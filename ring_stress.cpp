// Exercise the engine at full utility load. The timings are isolated DSP
// throughput on this machine, not a guarantee about a particular DAW session.
#include "Engine.h"
#include <chrono>
#include <iostream>
#include <stdexcept>

using CV = ControlVoltage;
using Bus = UtilityAudio;
void render(int sr, int mode) {
  Engine e(sr, .155f);
  e.candidate = 1;
  e.factor = 4;
  e.amp.sustain = 1;
  e.wave = 1;
  e.on(84);
  e.cents = {0, 703, 1200, 1700};
  e.delay = .35f;
  e.utilityOversampling = mode > 1;
  if (mode) {
    e.cv.audio = {Bus::mixer1,  Bus::mixer2, Bus::filter1,
                  Bus::filter2, Bus::delay1, Bus::delay2};
    for (int i = 0; i < 6; ++i)
      e.cv.atten[i] = {CV::osc1 + i % 4, CV::osc1 + (i + 1) % 4, CV::open, 0.f};
  }
  auto start = std::chrono::steady_clock::now();
  float peak = 0;
  double power = 0;
  for (int i = 0; i < sr; ++i) {
    if (mode == 3 && i % 127 == 0) {
      int k = i / 127;
      e.utilityOversampling = k % 3 != 0;
      e.hardSync.fill(k % 2);
      e.asymmetric = (k / 7) % 2;
      for (int j = 0; j < 6; ++j) {
        e.cv.audio[j] = (k + 5 * j) % Bus::count;
        e.cv.atten[j] = {int((k + 3 * j) % CV::sourceCount),
                         int((k * 7 + j) % CV::sourceCount), CV::open,
                         k % 2 ? 1.f : -1.f};
      }
      e.external = {float(std::sin(k)), float(std::cos(k))};
    }
    for (float x : e.tick()) {
      if (!std::isfinite(x))
        throw std::runtime_error("Nonfinite utility output");
      peak = std::max(peak, std::abs(x));
      power += double(x) * x;
    }
  }
  double elapsed =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - start)
          .count();
  if (peak > 8 || power < 1.e-5)
    throw std::runtime_error("Invalid utility level");
  const char *modes[] = {"unpatched", "six 1x", "six 4x", "switching"};
  std::cout << sr << " Hz " << modes[mode] << " peak " << peak << " RMS "
            << std::sqrt(power / (2 * sr)) << " elapsed seconds " << elapsed
            << " PASS\n";
}
int main() {
  for (int sr : {44100, 48000, 96000})
    for (int mode = 0; mode < 4; ++mode)
      render(sr, mode);
}
