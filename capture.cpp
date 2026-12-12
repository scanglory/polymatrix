#include "Engine.h"
#include <fstream>
#include <string>

// Native signal levels, no per-take normalization. One engine per patch.
int main() {
  for (int rate : {44100, 48000, 96000}) {
    for (int wave : {0, 1, 2, 4, 5}) {
      Engine e(rate, wave == 5 ? 0.155f : 0.25f);
      e.candidate = 1;
      e.factor = 4;
      e.count = 1;
      e.wave = wave == 5 ? 4 : wave;
      e.cutoff = 20000;
      e.res = e.spacing = e.detune = 0;
      e.amp = {0.002f, 0.15f, 1.f, 0.002f};
      std::ofstream out("build/a3_" + std::to_string(rate) + "_" +
                        std::to_string(wave) + ".f32", std::ios::binary);
      for (int i = 0; i < rate * 10; ++i) {
        const int sec = i / rate;
        if (i % rate == 0 && sec % 3 == 1) e.on(57);
        if (i % rate == 0 && sec % 3 == 2) e.off(57);
        auto frame = e.tick();
        out.write(reinterpret_cast<const char *>(frame.data()), sizeof(float)*2);
      }
      if (!out.good()) return 1;
    }
  }
}
