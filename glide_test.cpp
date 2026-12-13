#include "Engine.h"
#include <iostream>
#include <stdexcept>

void check(bool ok) {
  if (!ok)
    throw std::runtime_error("key priority or pitch path");
}
int main() {
  for (int sr : {44100, 48000, 96000}) {
    Engine e(sr);
    auto wait = [&](int frames) {
      while (frames--)
        check(std::isfinite(e.tick()[0]));
    };
    auto pitch = [&](double expected) {
      for (int i = 0; i < 4; ++i)
        check(std::abs(e.currentPitch(i) - expected) < .015);
    };
    e.setVoices(1);
    e.on(48);
    e.on(72);
    e.on(60);
    pitch(60);
    e.setPriority(2);
    pitch(72);
    e.setPriority(1);
    pitch(48);
    e.off(48);
    pitch(60);
    e.setVoices(2);
    check(e.assignedPitches()[0] == 72 && e.assignedPitches()[2] == 60);
    e.setVoices(1);
    e.off(72);
    e.setPriority(0);
    e.glideMs = 400;
    for (int curve : {0, 1, 2}) {
      e.glideType = curve;
      for (int step : {6, -12, 24}) {
        e.on(60 + step);
        int length = curve == 1 ? sr * std::abs(step) / 30 : sr * 2 / 5;
        wait(length / 2);
        pitch(60 + step * (curve == 2 ? 1. / (1. + std::exp(-2.5)) : .5));
        wait(length / 2 + 1);
        pitch(60 + step);
        e.off(60 + step);
        wait(length + 1);
        pitch(60);
      }
    }
    e.glideType = 1;
    e.gatedGlide = true;
    e.on(72);
    wait(sr / 10);
    e.off(60);
    e.off(72);
    wait(sr / 2);
    pitch(63);
    e.on(51);
    wait(sr / 5);
    pitch(57);
    e.off(51);
    e.legatoGlide = true;
    e.on(78);
    pitch(78);
    e.on(66);
    wait(sr / 5);
    pitch(72);
    std::cout << sr << " Hz priorities, mode switch, 9 intervals, gate, retarget and legato PASS\n";
  }
}
