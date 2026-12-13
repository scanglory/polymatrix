#include "Engine.h"
#include <cassert>
#include <cstdio>

int main() {
  int cases = 0;
  for (int mode : {2, 4})
    for (int policy = 1; policy <= 10; ++policy) {
      Engine e(48000);
      e.setVoices(mode);
      e.setAllocation(policy);
      e.gateHoldMs = 20;
      for (int i = 0; i <= mode; ++i)
        e.on(48 + 3 * i);
      auto verify = [&] {
        const auto pitches = e.assignedPitches();
        const auto tails = e.gateTail;
        std::array<bool, 4> active{};
        for (int i = 0; i < 4; ++i)
          active[i] = e.voiceActive(i);
        e.setVoices(mode);
        assert(pitches == e.assignedPitches());
        assert(tails == e.gateTail);
        for (int i = 0; i < 4; ++i)
          assert(active[i] == e.voiceActive(i));
        ++cases;
      };
      verify();
      e.tick();
      e.off(48 + 3 * mode);
      verify();
      e.tick();
      e.off(51);
      verify();
    }
  printf("%d repeated mode selections preserve steals, gate tails and releases "
         "PASS\n",
         cases);
}
