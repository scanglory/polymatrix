#include "Engine.h"
#include <iostream>
#include <stdexcept>
using CV = ControlVoltage;
using Bus = UtilityAudio;

int main() {
  for (int rate : {44100, 48000, 96000}) {
    Engine e(rate);
    e.candidate = 1;
    e.factor = 4;
    e.amp.sustain = 1;
    e.delay = .65f;
    e.feedback = .7f;
    e.noise = .85f;
    e.wave = 1;
    e.on(57);
    // Extract each tap as CV while the six rows also close audio loops.
    float peak = 0, peakTap = 0;
    double power = 0;
    for (int frame = 0; frame < 2 * rate; ++frame) {
      int k = frame / 127;
      if (frame % 127 == 0) {
        e.utilityOversampling = k % 4 < 2;
        e.asymmetric = k % 3 == 0;
        e.route = (k / 16) % 3;
        e.delayCircuit = (k / 32) % 3;
        for (int i = 0; i < 6; ++i) {
          e.cv.atten[i] = {CV::mixerReturn + (i+k) % 7,
                           CV::dc, CV::open, i % 2 ? -1.f : 1.f};
          e.cv.audio[i] = 1 + (i * 3 + k) % (Bus::count - 1);
        }
      }
      const float prior[]{e.mixTap, e.vcfTap[0], e.vcfTap[1], e.delayTap[0],
                          e.delayTap[1], e.preVolume[0], e.preVolume[1]};
      for (auto x : e.tick()) {
        if (!std::isfinite(x))
          throw std::runtime_error("nonfinite audio");
        power += x*x;
        peak = std::max(peak, std::abs(x));
      }
      for (int i = 0; i < 6; ++i) {
        float sample = prior[(i+k)%7];
        peakTap = std::max(peakTap,std::abs(sample));
        float expected = std::clamp(sample,-1.f,1.f) * e.cv.atten[i].amount;
        if (!std::isfinite(sample) || expected != e.cv.output[i])
          throw std::runtime_error("incorrect feedback sample");
      }
    }
    if (peak > 8 || power < .001)
      throw std::runtime_error("unexpected level");
    std::cout << rate << " Hz six returns, frame history and polarity, switched loops peak "
              << peak << " raw tap peak " << peakTap << " PASS\n";
  }
}
