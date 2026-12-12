#include "Engine.h"
#include <iostream>
#include <random>
#include <stdexcept>
static void require(bool pass, const char *what) {
  if (!pass)
    throw std::runtime_error(what);
}
using Keys = std::array<int, 4>;
static Keys sounding(const Engine &e) {
  Keys result;
  for (int i = 0; i < 4; i++)
    result[i] = e.voiceActive(i) ? int(e.assignedPitches()[i]) : -1;
  return result;
}
int main() {
  for (int mode : {2, 4})
    for (int policy : {7, 8, 9, 10}) {
      bool update = policy == 8 || policy == 10, restore = policy >= 9;
      Engine e(48000);
      e.setVoices(mode);
      e.setAllocation(policy);
      e.on(48);
      require(sounding(e) == Keys{48, 48, 48, 48}, "first key");
      e.on(55);
      require(sounding(e) == Keys{48, 48, 55, 55}, "pair split");
      if (mode == 4) {
        e.on(60);
        require(sounding(e) == Keys{48, 48, 60, 55}, "third");
        e.on(64);
        require(sounding(e) == Keys{48, 55, 60, 64}, "fourth");
      }
      e.on(72);
      require(sounding(e) ==
                  (mode == 2 ? Keys{72, 72, 55, 55} : Keys{72, 55, 60, 64}),
              "oldest steal");
      e.off(72);
      require(
          sounding(e) ==
              (restore
                   ? (mode == 2 ? Keys{48, 48, 55, 55} : Keys{48, 55, 60, 64})
               : update
                   ? (mode == 2 ? Keys{55, 55, 55, 55} : Keys{55, 55, 64, 60})
                   : (mode == 2 ? Keys{-1, -1, 55, 55} : Keys{-1, 55, 60, 64})),
          "note-off handling");
      e.off(48);
      e.off(55);
      e.off(60);
      e.off(64);
      for (int i = 0; i < 24000; i++)
        e.tick();
      require(e.amp.stage == Engine::ADSR::idle, "stuck envelope");
      e.on(57);
      e.on(57);
      e.on(62);
      e.off(57);
      require(sounding(e) ==
                  (update ? Keys{62, 62, 62, 62} : Keys{-1, -1, 62, 62}),
              "inner release");
      e.off(62);
      std::mt19937 rng(9000 + mode * 11 + policy);
      std::array<bool, 128> held{};
      for (int n = 0; n < 10000; n++) {
        int note = 48 + rng() % 9;
        if (rng() % 2) {
          e.on(note);
          held[note] = true;
        } else {
          e.off(note);
          held[note] = false;
        }
        if (n % 127 == 0) {
          e.setVoices(mode == 2 ? 4 : 2);
          e.setVoices(mode);
        }
        auto x = e.tick();
        require(std::isfinite(x[0] + x[1]), "nonfinite");
        if (std::count(held.begin(), held.end(), true)) {
          auto keys = sounding(e);
          for (int k : keys)
            if (k >= 0)
              require(k < 128 && held[k], "released pitch still playing");
          if (mode == 2)
            require(keys[0] == keys[1] && keys[2] == keys[3], "duo split");
          if (restore && update)
            for (int key : keys)
              require(key >= 0, "missing restored pitch");
        }
      }
      std::cout << mode << " voices, update " << update << ", recall "
                << restore
                << ", note order, steals, release and 10000 transitions PASS\n";
    }
}
