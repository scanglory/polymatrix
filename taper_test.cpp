#include "Engine.h"
#include <cassert>
#include <complex>
#include <cstdio>
#include <numbers>

int main() {
  for (float neg : {.15f, .4f, 1.2f})
    for (float pos : {.15f, .9f, 1.2f})
      for (float knee : {.25f, .72f, .95f}) {
        MixerModel::Curve curve{neg,pos,knee};
        float prior = -neg;
        for (int i = -5000; i <= 5000; ++i) {
          float x = i * .001f;
          float y = MixerModel::shape(x,curve);
          assert(y >= prior - 1.e-6f && y <= pos + 1.e-6f);
          if (x >= -neg*knee && x <= pos*knee)
            assert(y == x);
          prior = y;
        }
        auto onset = MixerModel::onset(1.f,1.f,curve);
        assert(std::abs(.8f*onset-std::min(neg,pos)*knee)<1.e-6f);
      }
  puts("27 bipolar curve combinations, linear range, monotonicity and first knee PASS");
  MixerModel::Channel c;
  for (float power : {1.f, 1.12f, 2.f, 3.f, 4.f}) {
    for (int i = 0; i <= 1000; i++) {
      float x = i / 1000.f;
      assert(std::abs(c.gain(x, power) - std::pow(x, power)) < 1e-6f);
      assert(c.gain(x, 3) == x * x * x);
    }
    for (float drive : {.1f, 1.f, 2.f, 8.f}) {
      float onset = MixerModel::onset(drive, power);
      assert(std::abs(std::pow(onset, power) * drive * .8f - .288f) < 1.e-6f);
    }
  }
  for (int rate : {44100, 48000, 96000}) {
    for (float power : {3.f, 1.12f}) {
      Engine e(rate, .155f);
      e.asymmetric = true;
      e.candidate = 1;
      e.factor = 4;
      e.mixerSource[0] = 5;
      e.mixerTaper = power;
      for (float level : {.4f, .5f, .6f, .8f}) {
        e.gain = {level, 0, 0, 0};
        std::complex<double> fundamental{}, second{};
        for (int i = -rate / 4; i < rate / 4; i++) {
          double t = 2 * std::numbers::pi * 220 * i / rate;
          e.external[0] = float(std::sin(t));
          e.tick();
          if (i >= 0) {
            fundamental += std::polar(1., t) * double(e.mixTap);
            second += std::polar(1., 2 * t) * double(e.mixTap);
          }
        }
        double db = 20 * std::log10(std::abs(second / fundamental));
        printf("%d Hz power %.2f level %.2f second harmonic %.2f dBc\n", rate,
               power, level, db);
        assert(std::isfinite(db));
        if (level <= .4f || (power == 3 && level <= .6f))
          assert(db < -85);
        else
          assert(db > -60);
      }
    }
    Engine e(rate);
    e.asymmetric = true;
    e.noise = .3f;
    e.on(57);
    for (int i = 0; i < rate; i++) {
      e.mixerTaper = (i / 127) % 2 ? 1.f : 4.f;
      e.mixerCurve = (i / 127) % 2 ? MixerModel::Curve{.15f,1.2f,.95f}
                                   : MixerModel::Curve{1.2f,.15f,.25f};
      auto y = e.tick();
      assert(std::isfinite(y[0] + y[1]) && std::abs(e.mixTap) < 1.4f);
    }
  }
  puts("Level law, onset, second harmonic and automation PASS");
}
