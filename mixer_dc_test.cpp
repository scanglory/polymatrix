#include "Engine.h"
#include <iostream>
#include <stdexcept>
using CV = ControlVoltage;
using Bus = UtilityAudio;
static void verify(bool ok, const char *why) {
  if (!ok)
    throw std::runtime_error(why);
}
int main() {
  for (int rate : {44100, 48000, 96000}) {
    for (bool oversample : {false, true}) {
      CV::Inputs in{};
      in[CV::dc] = 1;
      float alpha = 1 - std::exp(-1.f / (.004f * rate)),
            pole = 2 * 3.14159265f * 7 / rate;
      for (int batch = 0; batch < 2; ++batch) {
        CV cv;
        Bus bus;
        bus.oversample = oversample;
        bus.mixerDC = true;
        for (int i = 0; i < 6; i++) {
          cv.audio[i] = std::min(1 + i + batch * 6, int(Bus::delay2));
          cv.atten[i] = {CV::dc, CV::dc, CV::open, (i % 2 ? -.5f : .5f)};
        }
        for (int n = 0; n < rate / 2; ++n)
          bus.process(cv, in, alpha, pole, n == 0);
        for (int i = 0; i < 6; i++) {
          float expected = cv.audio[i] <= Bus::noise ? cv.atten[i].amount : 0.f;
          verify(std::abs(bus.feed(cv.audio[i], .25f) - expected) < .0001f,
                 "destination isolation");
        }
        cv.audio.fill(Bus::noise);
        for (int n = 0; n < rate / 4; ++n)
          bus.process(cv, in, alpha, pole, false);
        verify(std::abs(bus.feed(Bus::noise, 1)) < .0001f,
               "opposite bias cancellation");
        for (auto &row : cv.atten)
          row.amount = 1;
        for (int n = 0; n < rate / 4; ++n)
          bus.process(cv, in, alpha, pole, false);
        verify(std::abs(bus.feed(Bus::noise, 1) - 2) < .0001f,
               "bounded six-way sum");
        cv.audio.fill(Bus::off);
        for (int n = 0; n < rate / 4; ++n)
          bus.process(cv, in, alpha, pole, false);
        verify(bus.feed(Bus::noise, .25f) == .25f && !bus.active,
               "noise normal");
      }
      Engine e(rate);
      e.utilityOversampling = oversample;
      e.audioBus.mixerDC = true;
      e.setVoices(4);
      e.setAllocation(1);
      e.gain = {0, 1, 0, 0};
      e.cv.audio[0] = Bus::mixer2;
      e.cv.atten[0] = {CV::dc, 0, 0, .5f};
      auto settle = [&] {
        for (int i = 0; i < rate / 10; i++)
          e.tick();
        return e.mixTap;
      };
      e.on(60);
      verify(std::abs(settle()) < .0001f, "closed mixer gate");
      e.on(64);
      verify(std::abs(settle() - std::tanh(.17f)) < .0001f, "open mixer gate");
      e.off(64);
      verify(std::abs(settle()) < .0001f, "released mixer gate");
      e.noise = 1;
      e.cv.audio[0] = Bus::noise;
      verify(std::abs(settle() - std::tanh(.17f)) < .0001f,
             "ungated noise path");
      std::cout << rate << " Hz " << (oversample ? 4 : 1)
                << "x destinations, cancellation, clamp, normal, gate and "
                   "noise PASS\n";
    }
  }
}
