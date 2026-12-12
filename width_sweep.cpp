// Measure stock and offset oscillators across seven octaves on the engine tap.
#include "Engine.h"
#include <cstdio>
int main() {
  for (int sr : {44100, 48000, 96000})
    for (int midi : {33, 45, 57, 69, 81, 93, 105})
      for (int shape : {1, 4})
        for (bool bias : {false, true}) {
          Engine e(sr, .155f);
          e.candidate = 1;
          e.factor = 4;
          e.amp.sustain = 1;
          e.amp.curved = true;
          e.detune = 0;
          e.wave = shape;
          e.offsetPulses = bias;
          e.on(midi);
          for (int i = 0; i < sr + sr / 2; i++) {
            e.tick();
            if (i >= sr / 2 &&
                std::fwrite(&e.oscTap[0], sizeof(float), 1, stdout) != 1)
              return 1;
          }
        }
}
