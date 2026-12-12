#include "Engine.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <vector>

int main() {
  std::ofstream out("build/source.f32", std::ios::binary);
  std::ofstream cost("evidence/source_cpu.csv");
  cost << "rate,variant,one_core_pct\n";
  for (int rate : {44100, 48000, 96000})
    for (int factor : {1, 2, 4, 5}) {
      double elapsed = 0;
      std::vector<float> data(rate);
      for (int wave : {0, 1, 2, 3, 4})
        for (int drive : {1, 7}) {
          Engine e(rate);
          e.harmonicTop = factor == 5;
          e.sourceFactor = std::min(factor, 4);
          e.candidate = 1;
          e.factor = 4;
          e.wave = wave;
          e.drive = drive;
          e.count = 1;
          e.cutoff = 16000;
          e.spacing = 0;
          e.on(105);
          for (int i = 0; i < rate / 4; ++i)
            e.tick();
          auto start = std::chrono::steady_clock::now();
          for (auto &v : data)
            v = e.tick()[0];
          elapsed += std::chrono::duration<double>(
                         std::chrono::steady_clock::now() - start)
                         .count();
          out.write(reinterpret_cast<char *>(data.data()),
                    rate * sizeof(float));
        }
      cost << rate << ','
           << (factor == 5 ? "4x_harmonic" : std::to_string(factor) + "x")
           << ',' << elapsed * 10 << '\n';
    }
  return out.good() && cost.good() ? 0 : 1;
}
