// Direct branch tests. VST3 output isolation is covered by
// test_utility_audio.py.
#include "UtilityAudio.h"
#include <iostream>
#include <stdexcept>
using CV = ControlVoltage;
using Bus = UtilityAudio;
void require(bool ok, const char *message) {
  if (!ok)
    throw std::runtime_error(message);
}
int main() {
  for (int rate : {44100, 48000, 96000}) {
    CV cv;
    CV::Inputs in{};
    in[CV::dc] = 1;
    in[CV::externalL] = .5f;
    in[CV::externalR] = -.5f;
    Bus bus;
    float alpha = 1 - std::exp(-1.f / (rate * .004f));
    auto step = [&] {
      cv.process(in, alpha);
      bus.process(cv, in, alpha, 2 * 3.14159265f * 7 / rate, false);
      return bus.feed(Bus::amp1, .4f);
    };
    require(step() == .4f, "normal");
    cv.atten[0] = {CV::externalL, CV::dc, CV::cut1, -.8f};
    cv.audio[0] = Bus::amp1;
    float before = .4f, maxStep = 0;
    for (int i = 0; i < rate / 2; ++i) {
      float v = step();
      maxStep = std::max(maxStep, std::abs(v - before));
      before = v;
      if (i == rate / 1000)
        require(v < .3f, "faded patch");
    }
    require(maxStep < .006f && std::abs(before) < .0001f,
            "DC removal on audio only");
    require(std::abs(cv.values[CV::cut1] + .4f) < .0001f,
            "simultaneous DC-coupled CV");
    cv.atten[1] = {CV::externalR, CV::dc, CV::open, 1};
    cv.audio[1] = Bus::amp1;
    require(std::abs(step() - before) < 1e-5f,
            "second connection discontinuity");
    cv.audio = {};
    for (int i = 0; i < rate / 5; ++i) {
      float v = step();
      require(std::abs(v - before) < .008f, "disconnect discontinuity");
      before = v;
    }
    require(before == .4f && !bus.active, "normal restored");
    // Stress rapid changes of destination, source polarity and amount.
    float peak = 0;
    for (int i = 0; i < rate; ++i) {
      if (i % 17 == 0)
        for (int j = 0; j < 6; ++j) {
          cv.audio[j] = (i + 3 * j) % Bus::count;
          cv.atten[j] = {CV::externalL, CV::externalR, CV::open,
                         (i % 2) ? 1.f : -1.f};
        }
      in[CV::externalL] = std::sin(i * .079f);
      in[CV::externalR] = std::cos(i * .126f);
      step();
      for (int dest = 1; dest < Bus::count; ++dest) {
        float v = bus.feed(dest, 0.f);
        require(std::isfinite(v) && std::abs(v) < 4, "unstable repatching");
        peak = std::max(peak, std::abs(v));
      }
    }
    std::cout
        << rate
        << " Hz simultaneous CV, DC rejection, normal restore, patch step "
        << maxStep << ", rapid repatch peak " << peak << " PASS\n";
  }
}
