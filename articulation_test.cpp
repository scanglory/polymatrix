#include "Engine.h"
#include <complex>
#include <iostream>
#include <stdexcept>

#define check(x) verify((x), __LINE__)
void verify(bool ok, int line) {
  if (!ok)
    throw std::runtime_error(std::to_string(line));
}
int main() {
  for (int rate : {44100, 48000, 96000}) {
    float dt = 1.f / rate;
    Engine::ADSR env{.02f, .1f, .4f, .2f, true};
    env.start(dt);
    for (int i = 0; i < rate / 100; ++i)
      env.next(dt);
    check(env.value > .72 && env.value < .74);
    float mid = env.value;
    env.stop(dt);
    check(env.value == mid);
    for (int i = 0; i < rate / 100; ++i)
      env.next(dt);
    float before = env.value;
    env.start(dt);
    check(env.value == before && before < mid);
    for (int i = 0; i < rate / 50; ++i)
      env.next(dt);
    check(env.value == 1 && env.stage == Engine::ADSR::fall);
    for (int i = 0; i < rate / 10; ++i)
      env.next(dt);
    check(env.value == .4f && env.stage == Engine::ADSR::hold);
    env.stop(dt);
    for (int i = 0; i < rate / 5; ++i)
      env.next(dt);
    check(env.value == 0 && env.stage == Engine::ADSR::idle);
    Engine e(rate);
    e.amp.curved = e.contour.curved = true;
    e.on(57);
    for (int i = 0; i < rate / 4; ++i)
      e.tick();
    e.on(60);
    check(e.amp.stage == Engine::ADSR::hold);
    e.multiTrigger = true;
    e.on(64);
    check(e.amp.stage == Engine::ADSR::rise &&
          e.contour.stage == Engine::ADSR::rise);
    std::cout << rate << " Hz ADSR midpoint " << mid << " retrigger " << before
              << " PASS\n";
    for (int ms : {35, 312, 780}) {
      StereoDelay delay(rate);
      int first = -1;
      double area[3]{};
      std::complex<double> hf[3]{};
      for (int n = 0; n < rate * 3; ++n) {
        std::array<float, 2> x{n == 0 ? .01f : 0.f, 0};
        delay.process(x, 1, .6f, 0, ms, 0, true);
        if (n == 0)
          continue;
        if (first < 0 && std::abs(x[0]) > 1e-7)
          first = n;
        for (int k = 0; k < 3; ++k) {
          int offset = n - int(std::lround((k + 1) * ms * .001 * rate));
          if (offset < -2 || offset > rate / 100)
            continue;
          check(std::abs(x[1 - k % 2]) < 1.e-7f);
          area[k] += x[k % 2];
          hf[k] += double(x[k % 2]) *
                   std::polar(1., -2 * std::numbers::pi * 8000 * n / rate);
        }
      }
      check(std::abs(first - rate * ms * .001) < 1.1);
      check(std::abs(area[0] - .01) < 1.e-5);
      std::cout << ms << " ms onset " << first
                << " samples, 8 kHz relative to DC (dB)";
      for (int i = 0; i < 3; ++i) {
        if (i)
          check(std::abs(area[i] / area[i - 1] - .6) < .001 &&
                abs(hf[i]) < abs(hf[i - 1]));
        std::cout << " " << 20 * std::log10(abs(hf[i]) / area[i]);
      }
      std::cout << " PASS\n";
    }
    StereoDelay sweep(rate);
    for (int i = 0; i < rate * 4; ++i) {
      std::array<float, 2> frame{float(std::sin(440 * 6.28 * i / rate)), 0};
      sweep.process(frame, 1, 1, 10, (i / (rate / 2)) % 2 ? 780 : 35, -320,
                    (i / rate) % 2);
      for (float v : frame)
        check(std::isfinite(v) && std::abs(v) <= 2.001);
    }
  }
}
