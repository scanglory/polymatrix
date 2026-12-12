#include "Engine.h"
#include <complex>
#include <iomanip>
#include <iostream>
#include <stdexcept>
void require(bool ok, const char *name) {
  if (!ok)
    throw std::runtime_error(name);
}
constexpr double tau = 2 * std::numbers::pi;
struct Probe {
  double lo = 1, hi = -1, sum = 0, power = 0;
  std::complex<double> tone{}, second{}, difference{}, third{};
  double db(std::complex<double> x) const {
    return 20 * std::log10(std::max(1e-8, std::abs(x) / std::abs(tone)));
  }
};
Probe busTest(int sr, bool model, int count, float level) {
  Engine e(sr, .155f);
  e.candidate = 1;
  e.factor = 4;
  e.asymmetric = model;
  e.gain = {level, count == 2 ? level : 0.f, 0, 0};
  e.mixerSource = {5, 6, 0, 0};
  Probe p;
  for (int n = -sr / 8; n < sr; n++) {
    double t = n * tau / sr;
    e.external = {float(std::sin(220 * t)), float(std::sin(331 * t))};
    e.tick();
    if (n < 0)
      continue;
    double x = e.mixTap;
    p.lo = std::min(p.lo, x);
    p.hi = std::max(p.hi, x);
    p.sum += x;
    p.power += x * x;
    p.tone += x * std::polar(1., 220 * t);
    p.second += x * std::polar(1., 440 * t);
    p.third += x * std::polar(1., 660 * t);
    p.difference += x * std::polar(1., 111 * t);
  }
  p.sum /= sr;
  p.power = std::sqrt(p.power / sr);
  return p;
}
// Estimate oscillator pitch from interpolated rising zero crossings.
double measuredCents(int sr, float variance, float drift) {
  Engine e(sr);
  e.setVoices(1);
  e.detune = 0;
  e.pitchVariance = variance;
  e.drift = drift;
  e.wave = 3;
  e.on(69);
  double first = -1, last = 0, prior = 0;
  int periods = 0;
  for (int n = 0; n < sr; n++) {
    e.tick();
    double value = e.oscTap[0];
    if (prior < 0 && value >= 0 && n >= sr / 2) {
      last = n - value / (value - prior);
      if (first < 0)
        first = last;
      else
        periods++;
    }
    prior = value;
  }
  require(periods > 180, "oscillator crossings");
  double cents = 1200 * std::log2(periods * sr / ((last - first) * 440.));
  if (!drift)
    require(std::abs(cents - e.noteVariation[69]) < .1, "variation in audio");
  return cents;
}
int main() {
  std::cout << std::fixed << std::setprecision(4);
  for (int sr : {44100, 48000, 96000}) {
    auto tuned = measuredCents(sr, 0, 0), varied = measuredCents(sr, 40, 0),
         wandering = measuredCents(sr, 0, 12);
    require(std::abs(varied) > 1 && wandering > 2 && wandering < 12,
            "oscillator movement");
    std::cout << sr << " Hz measured A4 offsets (ct) neutral " << tuned
              << " varied " << varied << " drifting " << wandering << " PASS\n";
    for (bool model : {false, true}) {
      auto one = busTest(sr, model, 1, 1), two = busTest(sr, model, 2, 1);
      if (model) {
        require(one.lo > -.405 && one.lo < -.39 && one.hi > .75 && one.hi < .81,
                "single source rails");
        require(two.lo > -.405 && two.hi > .89 && two.hi < .91,
                "two source rails");
        require(one.db(one.second) > -30 && two.db(two.difference) > -30,
                "even products absent");
      } else
        require(one.db(one.second) < -95 && two.db(two.difference) < -95,
                "symmetric even product");
      std::cout << sr << (model ? " asymmetric" : " symmetric")
                << " single peak [" << one.lo << ", " << one.hi << "] H2 "
                << one.db(one.second) << " H3 " << one.db(one.third)
                << " dBc, dual peak [" << two.lo << ", " << two.hi
                << "] 111 Hz " << two.db(two.difference) << " dBc\n";
    }
    Engine e(sr);
    e.pitchVariance = 40;
    e.setVoices(2);
    e.setAllocation(4);
    e.on(60);
    auto a = e.noteVariation[60];
    e.on(67);
    e.on(71);
    e.off(71);
    require(e.noteVariation[60] == a && e.assignedPitches()[0] == 60,
            "restored note tuning");
    e.off(67);
    e.off(60);
    double minC = 40, maxC = -40;
    for (int n = 0; n < 256; n++) {
      e.on(60);
      double v = e.noteVariation[60];
      minC = std::min(minC, v);
      maxC = std::max(maxC, v);
      e.off(60);
    }
    require(minC >= -40 && maxC <= 40 && minC < -36 && maxC > 36,
            "note variation");
    require(MixerModel::tune(1200, 7, true, false) == 700 &&
                MixerModel::tune(-1200, 7, true, true) == -2400 &&
                MixerModel::tune(500, 0, false, false) == 0,
            "span");
    Engine dc(sr);
    dc.gain = {};
    dc.instrumentLevel = 1;
    dc.asymmetric = true;
    dc.external = {1, 1};
    dc.vcaMode = 2;
    float dcOutput = 0;
    for (int i = 0; i < sr; i++)
      dcOutput = dc.tick()[0];
    require(dc.mixTap > .75f && std::abs(dcOutput) < .0003f,
            "DC rejection on main");
    Engine noise(sr);
    noise.gain = {};
    noise.noise = 1;
    double raw = 0, filtered = 0;
    for (int i = 0; i < sr; i++) {
      noise.noiseHighPass = i < sr / 2 ? 0 : 8000;
      noise.tick();
      if (i < sr / 2)
        raw += noise.mixTap * noise.mixTap;
      else
        filtered += noise.mixTap * noise.mixTap;
    }
    require(filtered < .55 * raw, "noise HP");
    std::cout << sr
              << " Hz pitch span, variation, restored tuning, noise HP and DC "
                 "isolation PASS\n";
  }
  double last = 0;
  for (float level : {.2f, .4f, .5f, .6f, .8f, .9f, 1.f}) {
    auto p = busTest(48000, true, 1, level);
    require(p.power > last, "level monotonicity");
    last = p.power;
    std::cout << "level " << level << " RMS " << p.power
              << " loss vs linear bus after taper "
              << 20 * std::log10(p.power * std::sqrt(2.) /
                                 (.8 * level * level * level))
              << " dB\n";
  }
}
