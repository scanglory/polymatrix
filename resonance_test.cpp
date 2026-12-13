#include "Filter.h"
#include <cassert>
#include <cstdio>
#include <random>

int main() {
  std::mt19937 rng(47);
  std::uniform_real_distribution<float> noise(-1, 1);
  for (int rate : {44100, 48000, 96000})
    for (bool hp : {false, true}) {
      double worst = 0;
      for (float hz : {110, 220, 440, 880, 1760, 3520}) {
        Filter f{};
        double first = 0, last = 0, sum = 0, prev = 0;
        int n = 0;
        for (int i = 0; i < rate; ++i) {
          double y =
              f.tick(noise(rng) * 1e-6f, hz, 1, rate, 1, 4, hp, false, 1);
          if (i >= 3 * rate / 4) {
            sum += y * y;
            if (prev < 0 && y >= 0) {
              last = i - y / (y - prev);
              if (!n++)
                first = last;
            }
          }
          prev = y;
        }
        assert(n > 20 && sum / rate > 1e-5);
        double cents = 1200 * std::log2((n - 1) * rate / (last - first) / hz);
        worst = std::max(worst, std::abs(cents));
      }
      printf("%d %s 110-3520 Hz max absolute error %.3f cents\n", rate,
             hp ? "HP" : "LP", worst);
      assert(worst < 7);
      for (float res : {.78f, .84f}) {
        Filter f{};
        double sum = 0;
        for (int i = 0; i < rate; ++i) {
          float y =
              f.tick(noise(rng) * 1e-6f, 1000, res, rate, 1, 4, hp, false, 1);
          if (i >= 3 * rate / 4)
            sum += y * y;
        }
        assert(res < .8 ? sum / rate < 1e-9 : sum / rate > 1e-5);
      }
      Filter sweep{};
      for (int i = 0; i < rate; ++i) {
        float y = sweep.tick(8 * noise(rng), 20 * std::exp2(10.f * i / rate), 1,
                             rate, 1, 4, hp, true, 1);
        assert(std::isfinite(y) && std::abs(y) < 4);
      }
    }
  puts("Onset bracket and driven sweeps PASS");
}
