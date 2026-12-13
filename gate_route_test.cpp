#include "Engine.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using CV = ControlVoltage;
int main() {
  for (int rate : {44100,48000,96000}) {
    for (int row = 0; row < 6; ++row) {
      for (int side : {0,1}) {
        Engine e(rate);
        auto &eg = side ? e.amp : e.contour;
        auto &other = side ? e.contour : e.amp;
        auto &route = e.cv.atten[row];
        e.cv.trigger[side] = CV::utility1 + row;
        route = {CV::dc,CV::dc,CV::open,.2875f};
        e.on(60);
        e.tick();
        assert(eg.stage == Engine::ADSR::idle && other.stage == Engine::ADSR::rise);
        route.amount = .288f;
        e.tick();
        assert(eg.stage == Engine::ADSR::rise);
        e.off(60);
        e.tick();
        assert(eg.stage == Engine::ADSR::rise);
        route.amount = -.7f;
        e.tick();
        assert(eg.stage == Engine::ADSR::tail || eg.stage == Engine::ADSR::idle);
        e.on(62);
        e.cv.trigger[side] = CV::keys;
        e.tick();
        assert(eg.stage == Engine::ADSR::rise);
        if (row < 3) continue;
        e.cv.trigger[side] = CV::utility1 + row;
        route = {CV::filterEnd+side,CV::dc,CV::open,1};
        eg.attack = .011f;
        eg.release = .017f;
        int peaks = 0;
        float prev = 0;
        for (int j = 0; j < rate/4; ++j) {
          auto out = e.tick();
          assert(std::isfinite(out[0]+out[1]));
          if (eg.value >= .999f && prev < .999f) ++peaks;
          prev = eg.value;
        }
        assert(peaks >= 7 && peaks <= 10);
      }
    }
    std::printf("%d Hz both triggers on all six rows, threshold, keyboard restore and routed self loops PASS\n",rate);
  }
}
