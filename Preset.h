#pragma once
#include "Engine.h"
#include "PatchFile.h"
#include <cstdio>
#include <locale>
#include <memory>

// One schema for both directions. Only editable parameters are persisted.
template <class E, class F> void visitParameters(E &e, F field) {
#define P(key, lo, hi) field(#key, e.key, lo, hi)
  P(candidate, 0, 2);
  P(factor, 1, 4);
  P(sourceFactor, 1, 8);
  P(route, 0, 2);
  P(wave, 0, 4);
  P(count, 1, 4);
  P(harmonicTop, 0, 1);
  P(cutoff, 20, 20000);
  P(res, 0, 1);
  P(res2, -1, 1);
  P(tracking, 0, 1);
  P(drive, 0, 10);
  P(noise, 0, 1);
  P(drift, 0, 100);
  P(detune, -100, 100);
  P(envAmount, -8, 8);
  P(spacing, -6, 6);
  P(delay, 0, 1);
  P(feedback, -.92f, .92f);
  P(depthMs, 0, 10);
  P(timeMs, 35, 780);
  P(spacingMs, -745, 745);
  P(pingPong, 0, 1);
  P(multiTrigger, 0, 1);
  P(resetPhase, 0, 1);
  P(amp.attack, .002f, 10);
  P(amp.decay, .002f, 10);
  P(amp.sustain, 0, 1);
  P(amp.release, .002f, 10);
  P(amp.curved, 0, 1);
  P(contour.attack, .002f, 10);
  P(contour.decay, .002f, 10);
  P(contour.sustain, 0, 1);
  P(contour.release, .002f, 10);
  P(contour.curved, 0, 1);
  P(mod.rateHz, .07f, 20.001f);
  P(mod.auxHz, .07f, 20.001f);
  P(mod.pitchCents, 0, 200);
  P(mod.filterOctaves, -4, 4);
  P(mod.auxOctaves, -4, 4);
  P(mod.pwm, 0, .09f);
  P(mod.group, 0, 2);
  P(cents[0], -4800, 4800);
  P(cents[1], -4800, 4800);
  P(cents[2], -4800, 4800);
  P(cents[3], -4800, 4800);
  P(gain[0], 0, 2);
  P(gain[1], 0, 2);
  P(gain[2], 0, 2);
  P(gain[3], 0, 2);
#undef P
}
inline std::string presetText(const Engine &e) {
  std::ostringstream out;
  out.imbue(std::locale::classic());
  out << std::setprecision(9) << "Bentriarch 1\nduty " << e.duty()
      << "\nvoices " << e.voiceLimit() << "\n";
  visitParameters(e, [&](auto key, auto value, auto, auto) {
    out << key << ' ' << value << '\n';
  });
  out << "matrix\n";
  printPatch(out, e.matrix);
  out << "end\n";
  return out.str();
}
inline std::unique_ptr<Engine> readPreset(std::istream &in, double rate) {
  in.imbue(std::locale::classic());
  std::string token;
  int version, voices;
  float duty;
  if (!(in >> token >> version) || token != "Bentriarch" || version != 1 ||
      !(in >> token >> duty) || token != "duty" ||
      !(duty >= .05f && duty <= .95f) || !(in >> token >> voices) ||
      token != "voices" || (voices != 1 && voices != 2 && voices != 4))
    return {};
  auto e = std::make_unique<Engine>(rate, duty);
  e->setVoices(voices);
  bool valid = true;
  visitParameters(*e, [&](auto key, auto &v, auto lo, auto hi) {
    if (!(in >> token) || token != key || !(in >> v) || !std::isfinite(v) ||
        v < lo || v > hi)
      valid = false;
  });
  if (!valid || (e->factor & (e->factor - 1)) ||
      (e->sourceFactor & (e->sourceFactor - 1)) || !(in >> token) ||
      token != "matrix")
    return {};
  std::string line;
  std::stringstream routes;
  while (std::getline(in, line) && line != "end")
    routes << line << '\n';
  if (line != "end" || in >> token || !readPatch(routes, e->matrix))
    return {};
  return e;
}
inline bool saveNewPreset(const char *path, const Engine &e) {
  auto data = presetText(e);
  auto *f = std::fopen(path, "wx");
  if (!f)
    return false;
  bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
  return std::fclose(f) == 0 && ok;
}
