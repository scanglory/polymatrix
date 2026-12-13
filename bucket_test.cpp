#include "StereoDelay.h"
#include <cassert>
#include <cstdio>

static double gain(int rate, int circuit, float ms, float hz, float level) {
  StereoDelay d{float(rate)};
  int skip = int(rate * (ms * .001 + .15));
  double sum = 0;
  for (int n = 0; n < skip + rate / 10; ++n) {
    std::array<float, 2> x{
        level * float(std::sin(2 * std::numbers::pi * n * hz / rate)), 0};
    d.process(x, 1, 0, 0, ms, 0, false, nullptr, {}, {}, circuit, 3000);
    assert(x[1] == 0 && x == d.taps());
    if (n >= skip)
      sum += x[0] * x[0];
  }
  return 10 * std::log10(sum / (rate / 10) * 2 / (level * level));
}

int main() {
  for (int rate : {44100, 48000, 96000}) {
    // One quarter of the line at 400 ms, remaining three quarters at 200 ms.
    BucketDelay line(rate);
    int first = -1;
    for (int n = 0; n < rate / 2; ++n) {
      float y = line.tick(n < rate / 100 ? .4f : 0.f, n < rate / 10 ? 400 : 200,
                          rate, 0);
      if (first < 0 && std::abs(y) > 1.e-6f)
        first = n;
    }
    assert(std::abs(first - rate / 4) < rate * .001);
    printf("%d Hz clock change, first arrival %.3f ms\n", rate,
           first * 1000. / rate);
    for (int circuit : {3, 4}) {
      double low = gain(rate, circuit, 375, 220, .2f);
      double treble = gain(rate, circuit, 375, 3000, .2f);
      double shortHigh = gain(rate, circuit, 75, 3000, .2f);
      double quiet = gain(rate, circuit, 375, 220, .002f);
      double loud = gain(rate, circuit, 375, 220, .9f);
      printf("%d Hz mode %d, 375 ms gain dB at 220 and 3000 Hz %.2f %.2f, 75 "
             "ms at 3000 Hz %.2f, quiet/loud 220 Hz %.2f %.2f\n",
             rate, circuit, low, treble, shortHigh, quiet, loud);
      assert(std::abs(low) < 2 && treble < low - 10 && shortHigh > treble + 8);
      assert(std::abs(quiet) < 2 && loud < quiet - 1);
      StereoDelay ping{float(rate)};
      float a = 0, b = 0, c = 0;
      for (int n = 0; n < rate; ++n) {
        std::array<float, 2> x{n < rate / 50 ? .3f : 0.f, 0};
        ping.process(x, 1, .4, 0, 200, -100, true, nullptr, {}, {}, circuit);
        if (n < rate / 10 - 2)
          assert(x[0] == 0);
        if (n < rate * 3 / 10 - 3)
          assert(x[1] == 0);
        if (n >= rate / 10 && n < rate / 5)
          a = std::max(a, std::abs(x[0]));
        if (n >= rate * 3 / 10 && n < rate * 4 / 10)
          b = std::max(b, std::abs(x[1]));
        if (n >= rate * 4 / 10 && n < rate / 2)
          c = std::max(c, std::abs(x[0]));
      }
      assert(a > .01 && b > .001 && c > .0001);
    }
    StereoDelay live{float(rate)};
    float maxJump = 0, last = 0, peak = 0;
    for (int n = 0; n < rate * 9; ++n) {
      int sec = n / rate;
      int mode = sec < 1    ? 1
                 : sec < 3  ? 3
                 : sec == 3 ? 4
                 : sec == 4 ? 2
                 : sec == 5 ? 3
                 : sec == 6 ? 0
                            : 4;
      std::array<float, 2> y{
          float(.22 * std::sin(2 * std::numbers::pi * n * 110 / rate)), 0};
      live.process(y, 1, sec < 3 ? .1f : .92f, 0, sec >= 6 ? 3000 : 125, 0,
                   false, nullptr, {}, {}, mode, 3000);
      for (float v : y)
        assert(std::isfinite(v) && std::abs(v) <= 1.001);
      if (n > rate / 2 && sec < 3)
        maxJump = std::max(maxJump, std::abs(y[0] - last));
      if (sec >= 4)
        peak = std::max(peak, std::abs(y[0]));
      last = y[0];
    }
    printf("%d Hz live handoff max step %.6f stress peak %.5f\n", rate, maxJump,
           peak);
    assert(maxJump < .04f && peak > .01f);
  }
  puts("Variable transit, bandwidth, dynamics, stereo ping pong and live "
       "switching PASS");
}
