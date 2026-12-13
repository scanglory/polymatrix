#include "DelayClock.h"
#include "StereoDelay.h"
#include <cassert>
#include <iostream>
int main() {
  for (int sr : {44100, 48000, 96000}) {
    DelayClock local;
    local.source = DelayClock::tapped;
    local.division = 5;
    local.quarter = 800;
    local.left = 3;
    for (int n = 0; n < sr; ++n) {
      auto a = local.tick(sr, {float(n % 500 < 10), 1}, 780, 0, {}, 250);
      assert(a[0] == 400 && a[1] == 800 && local.synced);
    }
    local.source = 0;
    auto capped = local.tick(sr, {}, 780, 0, {});
    assert(capped[0] == 400 && capped[1] == 780);
    local.extended = true;
    local.quarter = 2000;
    local.division = 6;
    auto longHost = local.tick(sr, {}, 780, 0, {});
    assert(longHost[0] == 1000 && longHost[1] == 3000);
    local.division = 0;
    auto free = local.tick(sr, {}, 780, 0, {-.5f, 1});
    assert(free[0] == 630 && free[1] == 3000 && !local.synced);
    local.extended = false;
    auto normal = local.tick(sr, {}, 500, 0, {-.5f, .5f});
    assert(normal[0] == 350 && normal[1] == 650);
    std::cout << sr << " Hz independent tap, host cap, long host, free CV and restore PASS\n";
    DelayClock clock;
    clock.source = 2;
    clock.division = 5;
    clock.left = 3;
    for (int i = 0; i <= sr / 2; i++) {
      clock.tick(sr, {float(i % (sr / 2) < 20), float(i % 500 == 0)}, 312, -77,
                 {});
      assert(clock.synced == (i == sr / 2));
    }
    assert(clock.base[0] == 250 && clock.base[1] == 500);
    clock.cvMode = 1;
    auto t = clock.tick(sr, {}, 312, -77, {-1, 1});
    assert(std::abs(t[0] - 167.5) < .01 && std::abs(t[1] - 665) < .01);
    clock.cvMode = 2;
    t = clock.tick(sr, {}, 312, -77, {.2, -.2});
    assert(t[0] == 375 && t[1] == 375);
    for (int i = 0; i < sr * 4; i++)
      clock.tick(sr, {}, 312, -77, {});
    assert(!clock.synced && clock.base[0] == 235 && clock.base[1] == 312);
    clock.source = 3;
    for (int i = 0; i <= sr; i++)
      clock.tick(sr, {0, float(i % sr == 0)}, 312, -77, {});
    assert(clock.synced && clock.base[1] == 1000);
    float peaks[3]{};
    for (int mode = 0; mode < 3; mode++) {
      StereoDelay line(sr);
      for (int n = 0; n < 2 * sr; n++) {
        std::array<float, 2> x{float(!n), float(!n)};
        line.process(x, 1, 0, 0, 1200, -1000, false, nullptr, {}, {}, mode,
                     3000);
        if (!n)
          assert(x[0] == float(mode == 0));
        if (n && n < sr / 5)
          assert(x[0] == 0);
        if (n && n < sr * 6 / 5)
          assert(x[1] == 0);
        if (n == sr / 5)
          assert(x[0] > 0);
        if (n == sr * 6 / 5)
          assert(x[1] > 0);
        if (n)
          peaks[mode] = std::max(peaks[mode], x[0]);
      }
    }
    assert(peaks[2] < peaks[1] && peaks[0] == peaks[1]);
    // Exercise the longest read across multiple ring wraps, then automate the
    // clock, polarity, ping pong and tone while the line is still energized.
    StereoDelay longLine(sr);
    for (int n = 0; n < 10 * sr; n++) {
      bool hit = n == 0 || n == 3 * sr + 7;
      std::array<float, 2> x{float(hit), 0};
      bool stress = n >= 7 * sr;
      int step = n / 127;
      longLine.process(x, 1, stress ? (step % 2 ? 1.f : -1.f) : 0.f,
                       stress ? 10 : 0, stress && step % 2 ? 35 : 3000, 0,
                       stress && step % 3, nullptr, {}, {},
                       stress ? step % 3 : 1, stress && step % 4 ? 780 : 3000);
      if (!stress) {
        if (n == 3 * sr || n == 6 * sr + 7)
          assert(x[0] > 0);
        if (n < 3 * sr || (n > 4 * sr && n < 6 * sr + 7))
          assert(std::abs(x[0]) < 1.e-6f);
      }
      for (auto y : x)
        assert(std::isfinite(y) && std::abs(y) < 1.01);
    }
    StereoDelay driven(sr);
    float peak = 0, tail = 0;
    for (int n = 0; n < sr * 6; n++) {
      std::array<float, 2> x{
          n < sr / 50
              ? .02f * float(std::sin(n * 2 * std::numbers::pi * 440 / sr))
              : 0.f,
          0};
      driven.process(x, 1, n < sr * 4 ? .92f : 0, 0, 60, 0, true, nullptr, {},
                     {}, 1);
      for (float y : x) {
        assert(std::isfinite(y) && std::abs(y) <= 1.001);
        if (n > sr * 3 && n < sr * 4)
          peak = std::max(peak, std::abs(y));
        if (n > sr * 5)
          tail = std::max(tail, std::abs(y));
      }
    }
    assert(peak > .4 && tail < .0001);
    std::cout << sr
              << " Hz external L/R, timeout, divisions, CV steps and bends, "
                 "wet-only 200/1200 ms taps, 3 s wraps and automation PASS. "
                 "Bright / dark impulse peaks "
              << peaks[1] << " / " << peaks[2] << ", driven peak " << peak
              << ", after feedback cut " << tail << "\n";
  }
}
