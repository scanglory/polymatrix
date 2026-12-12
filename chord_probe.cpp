#include "Engine.h"
#include <chrono>
#include <fstream>
#include <vector>

// All chord tones and their intermodulation products fall on a 37 Hz grid.
// None of the three sample rates is an integer multiple of that grid.
int main() {
  std::ofstream out("build/chords.f32", std::ios::binary);
  std::ofstream timing("evidence/chord_cpu.csv");
  timing << "rate,lowest_hz,duty,drive,source_factor,one_core_pct\n";
  constexpr int ratios[]{11, 14, 17, 21};
  for (int rate : {44100, 48000, 96000})
    for (int octave : {1, 4})
      for (float duty : {0.25f, 0.155f})
        for (int drive : {1, 7})
          for (int os : {1, 4, 8}) {
            Engine e(rate, duty);
            e.candidate = 1;
            e.factor = 4;
            e.sourceFactor = os;
            e.wave = 4;
            e.count = 4;
            e.cutoff = 16000;
            e.spacing = e.detune = 0;
            e.drive = drive;
            for (int i = 0; i < 4; ++i) {
              int note = 69 + i;
              e.cents[i] =
                  1200 * std::log2(37.f * ratios[i] * octave / 440.f) - 100 * i;
              e.on(note);
            }
            std::vector<float> data(rate);
            for (int i = 0; i < rate / 4; ++i)
              e.tick();
            auto start = std::chrono::steady_clock::now();
            for (auto &v : data)
              v = e.tick()[0];
            double elapsed = std::chrono::duration<double>(
                                 std::chrono::steady_clock::now() - start)
                                 .count();
            timing << rate << ',' << 407 * octave << ',' << duty << ',' << drive
                   << ',' << os << ',' << 100 * elapsed << '\n';
            for (int note : {70, 72, 69, 71})
              e.off(note);
            float tail = 0;
            for (int i = 0; i < rate / 2; ++i) {
              float v = e.tick()[0];
              if (!std::isfinite(v))
                return 2;
              if (i > rate / 3)
                tail = std::max(tail, std::abs(v));
            }
            if (tail > 1.e-5f)
              return 3;
            out.write(reinterpret_cast<const char *>(data.data()),
                      data.size() * sizeof(float));
          }
  return out.good() && timing.good() ? 0 : 1;
}
