// 220 Hz, one second of oscillator 1 after envelope settling. The final two
// rows are isolated duty experiments. Neither changes the instrument.
#include "Engine.h"
#include <cstdio>
int main() {
  for (int wave : {0, 1, 2, 4, 5, 6}) {
    Engine e(48000, wave == 6 ? .15234375f : .155f);
    e.candidate = 1;
    e.factor = 4;
    e.amp.curved = e.contour.curved = true;
    e.detune = 0;
    e.wave = wave == 5 ? 1 : wave == 6 ? 4 : wave;
    if (wave == 5) {
      e.fmSource[0] = 5;
      e.external[0] = 1;
      e.pulseDepth[0] = .0046f;
    }
    e.amp.sustain = 1;
    e.on(57);
    for (int n = 0; n < 96000; n++) {
      e.tick();
      if (n >= 48000 &&
          std::fwrite(&e.oscTap[0], sizeof(float), 1, stdout) != 1)
        return 1;
    }
  }
}
