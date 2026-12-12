// Four bars at 128 BPM. Square then narrow pulse. No imported audio.
#include "Engine.h"
#include <cstdio>
int main() {
  constexpr int step = 5625;
  for (bool adjust : {false, true})
    for (int shape : {1, 4}) {
      Engine e(48000, adjust && shape == 4 ? .15234375f : .155f);
      e.factor = 4;
      e.candidate = 1;
      e.wave = shape;
      e.detune = 0;
      e.amp.curved = e.contour.curved = true;
      e.gain = {1, 0, 0, 0};
      e.cutoff = 1680;
      e.envAmount = 1.8f;
      e.res = .24f;
      e.amp.attack = .004f;
      e.amp.decay = .13f;
      e.amp.sustain = .45f;
      e.amp.release = .085f;
      e.contour.attack = .003f;
      e.contour.decay = .16f;
      e.contour.sustain = .1f;
      e.timeMs = 351.5625f;
      e.spacingMs = -117.1875f;
      e.delay = .12f;
      e.feedback = .27f;
      if (adjust && shape == 1) {
        e.fmSource[0] = 5;
        e.external[0] = 1;
        e.pulseDepth[0] = .0046f;
      }
      int notes[]{42, 49, 57, 56, 54, 42, 45, 52, 49, 42};
      int starts[]{0, 3, 6, 9, 12, 16, 19, 22, 25, 27};
      for (int n = 0; n < 32 * step; n++) {
        for (int i = 0; i < 10; i++) {
          if (n == starts[i] * step)
            e.on(notes[i]);
          if (n == starts[i] * step + (i == 9 ? 3 : 1) * step + 1700)
            e.off(notes[i]);
        }
        auto audio = e.tick();
        if (std::fwrite(audio.data(), sizeof(float), 2, stdout) != 2)
          return 1;
      }
    }
}
