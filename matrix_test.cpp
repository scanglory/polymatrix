#include "Engine.h"
#include "PatchFile.h"
#include <iostream>
#include <stdexcept>
void check(bool v) {
  if (!v)
    throw std::runtime_error("matrix regression");
}
int main() {
  Matrix saved;
  for (unsigned i = 0; i < 6; ++i)
    for (unsigned j = 0; j < 12; ++j) {
      Matrix m;
      check(m.set(i, j, -.75f));
      std::array<float, 6> inputs{};
      inputs[i] = 1;
      auto y = m.process(inputs, .01f);
      check(y[j] < 0 && y[j] > -.01f);
      for (int n = 0; n < 2000; ++n)
        y = m.process(inputs, .01f);
      for (unsigned k = 0; k < 12; ++k)
        check(std::abs(y[k] - (k == j ? -.75f : 0.f)) < 1.e-5);
      check(m.set(i, j, 0));
      for (int n = 0; n < 2000; ++n)
        y = m.process(inputs, .01f);
      check(y[j] == 0);
      check(saved.set(i, j, ((int(i) * 12 + int(j)) - 36) / 37.f));
    }
  std::stringstream text;
  printPatch(text, saved);
  Matrix copy;
  check(readPatch(text, copy) && copy.depth == saved.depth);
  for (auto bad : {"sine cutoff nan", "sine pitch1 1.001", "wheel x 0",
                   "x width 0.3", "bend drive 0 x", "sine width"}) {
    std::istringstream file(std::string("triangle cutoff 1\n") + bad);
    check(!readPatch(file, copy) && copy.depth == saved.depth);
  }
  std::cout << "PASS 72 inverted routes, isolation, slew, disconnect, round "
               "trip and six rejected patches\n";
  std::ifstream file("patches/tidal.matrix");
  Matrix tidal;
  check(readPatch(file, tidal));
  for (int rate : {44100, 48000, 96000}) {
    Engine dry(rate, .155f), wet(rate, .155f);
    for (auto *e : {&dry, &wet}) {
      e->candidate = 1;
      e->factor = 4;
      e->wave = 4;
      e->on(52);
    }
    wet.matrix = tidal;
    double total = 0;
    float peak = 0;
    for (int n = 0; n < rate * 2; ++n) {
      if (n == rate / 2)
        for (auto &row : wet.matrix.depth)
          row.fill(1);
      if (n == rate)
        for (auto &row : wet.matrix.depth)
          row.fill(-1);
      if (n == rate * 3 / 2)
        wet.matrix.depth = {};
      auto a = dry.tick(), b = wet.tick();
      for (int i = 0; i < 2; ++i) {
        check(std::isfinite(b[i]) && std::abs(b[i]) < 3);
        peak = std::max(peak, std::abs(b[i]));
        if (n < rate / 2)
          total += std::abs(b[i] - a[i]);
      }
    }
    check(total > rate * .01);
    std::cout << rate << " Hz PASS Tidal mean absolute change " << total / rate
              << " stress peak " << peak << "\n";
  }
}
