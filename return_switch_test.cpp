#include "Engine.h"
#include <iostream>
#include <stdexcept>
using CV = ControlVoltage;

void run(int rate, bool quality, bool control) {
  Engine e(rate);
  e.utilityOversampling = quality;
  e.setVoices(1);
  e.wave = 3;
  e.amp.sustain = 1;
  e.gain = {1, 0, 0, 0};
  e.detune = 0;
  e.cv.audio[0] = UtilityAudio::amp1;
  auto &row = e.cv.atten[0];
  row = control ? CV::Utility{CV::dc, CV::osc1, CV::open, 0.f}
                : CV::Utility{CV::osc1, CV::dc, CV::open, .7f};
  e.on(42);
  float last = 0, normal = 0, edge = 0;
  for (int i = 0; i < rate; i++) {
    if (i > rate / 3 && i % 2203 == 0)
      (control ? row.cv : row.source) =
          (i / 2203) % 2 ? CV::osc1 : CV::filterReturn2;
    float x = e.tick()[0], d = std::abs(x - last);
    if (!std::isfinite(x))
      throw std::runtime_error("invalid audio");
    last = x;
    if (i > rate / 4 && i < rate / 3)
      normal = std::max(normal, d);
    if (i >= rate / 3)
      edge = std::max(edge, d);
  }
  if (normal < .001f || edge > 1.5f * normal)
    throw std::runtime_error("return transition step");
  std::cout << rate << " Hz " << (quality ? "4x" : "1x")
            << (control ? " gain" : " input") << " normal " << normal
            << " switching " << edge << " PASS\n";
}

int main() {
  for (int rate : {44100, 48000, 96000})
    for (bool quality : {false, true})
      for (bool gain : {false, true})
        run(rate, quality, gain);
}
