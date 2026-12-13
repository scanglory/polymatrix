#include "Engine.h"
#include <cassert>
#include <cstdio>
#include <random>
using CV = ControlVoltage;
using Bus = UtilityAudio;
int main() {
  static_assert(CV::audioBase + Bus::count == 35);
  CV::Inputs in{};
  in[CV::dc] = 1;
  in[CV::externalL] = .5;
  for (bool oversample : {false, true}) {
    int tested = 0;
    for (int row = 0; row < 6; ++row) {
      for (int dest = 7; dest < 35; dest++) {
        CV cv;
        cv.atten[row] = {CV::externalL, CV::dc, 0, .5f};
        cv.connectMults({row + 1, dest, dest, row + 1, dest, 0, row + 1, 0});
        cv.process(in, 1);
        Bus bus;
        bus.oversample = oversample;
        bus.process(cv, in, 1, 0, true);
        if (dest <= CV::audioBase) {
          assert(cv.patched[dest - 6] && cv.values[dest - 6] == .25f);
          assert(!bus.active);
        } else {
          int jack = dest - CV::audioBase;
          assert(std::abs(bus.feed(jack, .8f) - .25f) < 1.e-5f);
          for (int i = 1; i < Bus::count; i++)
            if (i != jack)
              assert(bus.feed(i, .8f) == .8f);
        }
        tested++;
      }
    }
    printf(
        "%dx: %d unique source/destination pairs with repeated sockets PASS\n",
        oversample ? 4 : 1, tested);
    CV cv;
    Bus bus;
    bus.oversample = oversample;
    cv.atten[0].amount = .25;
    cv.atten[1].amount = .5;
    cv.atten[2].amount = -.125;
    const int jack = CV::audioBase + Bus::filter1;
    cv.connectMults(
        {1, 2, 3, jack, 1, 6 + CV::pitch1, 6 + CV::cut1, 6 + CV::mix});
    cv.process(in, 1);
    bus.process(cv, in, 1, 0, true);
    assert(cv.output[1] == .5f && cv.values[CV::pitch4] == .25f &&
           cv.values[CV::cut2] == .25f && cv.values[CV::mix] == .25f);
    assert(std::abs(bus.feed(Bus::filter1, 0) - .625f) < 1.e-5f);
    cv.audio[1] = Bus::filter1;
    cv.atten[0].target = CV::cut1;
    cv.process(in, 1);
    bus.process(cv, in, 1, 0, false);
    assert(cv.values[CV::cut1] == .25f &&
           std::abs(bus.feed(Bus::filter1, 0) - .625f) < 1.e-5f);
    cv.audio[1] = 0;
    cv.atten[0].target = 0;
    cv.connectMults(
        {2, jack, jack + 1, jack + 2, 4, 6 + CV::pitch2, 6 + CV::cut2, 0});
    cv.process(in, 1);
    assert(cv.output[1] == .75f && cv.patched[CV::pitch2] &&
           cv.patched[CV::cut2]);
    for (int i = 0; i < 512; i++)
      bus.process(cv, in, .1f, 0, false);
    for (int i = 0; i < 3; i++)
      assert(std::abs(bus.feed(Bus::filter1 + i, 0) - .75f) < 1.e-5f);
    cv.connectMults({});
    for (int i = 0; i < 512; i++)
      bus.process(cv, in, .1f, 0, false);
    assert(!bus.active && bus.feed(Bus::filter1, .88f) == .88f);
  }
  puts("Both mults, three-source sum, mixed branches, cascade, duplicates and "
       "disconnect PASS");

  for (int rate : {44100, 48000, 96000}) {
    Engine e(rate);
    e.factor = 4;
    e.candidate = 1;
    e.setVoices(1);
    e.on(57);
    e.delay = .3f;
    e.feedback = .65f;
    e.cv.atten[0] = {CV::filterReturn2, CV::dc, 0, .8f};
    e.cv.atten[1] = {CV::osc1, CV::dc, 0, .5f};
    e.cv.atten[2] = {CV::mixerReturn, CV::dc, 0, -.7f};
    e.cv.atten[3] = {CV::delayReturn1, CV::dc, 0, .8f};
    e.cv.atten[4] = {CV::mainReturnR, CV::dc, 0, .6f};
    e.cv.atten[5] = {CV::osc2, CV::dc, 0, -.4f};
    std::mt19937 rng(50);
    float peak = 0;
    for (int frame = 0; frame < rate; ++frame) {
      if (frame % 37 == 0) {
        std::array<int, 8> plugs{};
        for (int group : {0, 4}) {
          plugs[group] = 1 + int(rng() % 6);
          plugs[group + 1] = CV::audioBase + 1 + int(rng() % 11);
          plugs[group + 2] = 7 + int(rng() % 17);
          plugs[group + 3] = int(rng() % 35);
        }
        e.cv.connectMults(plugs);
        e.utilityOversampling = (rng() % 2) != 0;
      }
      for (float x : e.tick()) {
        assert(std::isfinite(x) && std::abs(x) < 1.f);
        peak = std::max(peak, std::abs(x));
      }
    }
    assert(peak > .001f);
    e.cv.connectMults({});
    for (int frame = 0; frame < rate / 4; ++frame)
      e.tick();
    assert(!e.audioBus.active);
    printf("%d Hz repatch every 37 samples with feedback and quality "
           "switching, peak %.4f PASS\n",
           rate, peak);
  }
}
