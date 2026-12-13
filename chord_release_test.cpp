#include "Engine.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <vector>

int main() {
  int cases = 0;
  for (int mode : {1, 2, 4})
    for (int policy = 0; policy <= 10; ++policy)
      for (int size : {mode, mode + 1, mode + 2}) {
        if (size == 1)
          continue;
        Engine base(48000);
        base.setVoices(mode);
        base.setAllocation(policy);
        base.glideMs = 150;
        base.glideType = policy % 3;
        base.tracking = 1;
        base.gateHoldMs = 24;
        std::vector<int> keys;
        for (int n = 0; n < size; ++n) {
          keys.push_back(48 + 3*n);
          base.on(keys.back());
          for (int i = 0; i < 64; ++i)
            base.tick();
        }
        std::array<std::array<float, 2>, 16> reference{};
        bool first = true;
        do {
          Engine e = base;
          for (int k : keys)
            e.off(k);
          for (int i = 0; i < 4; ++i)
            if (e.voiceActive(i) != base.voiceActive(i) ||
                e.assignedPitches()[i] != base.assignedPitches()[i])
              throw std::runtime_error("changed sounding chord");
          for (auto &sample : reference) {
            auto x = e.tick();
            if (first) sample = x;
            if (x != sample)
              throw std::runtime_error("release changed with order");
          }
          e.on(73);
          if (std::find(e.assignedPitches().begin(), e.assignedPitches().end(),73)
              == e.assignedPitches().end())
            throw std::runtime_error("new key after release");
          first = false;
          ++cases;
        } while (std::next_permutation(keys.begin(), keys.end()));
      }
  std::cout << cases << " release permutations across mono, duo, four notes, "
               "all allocation policies and up to two steals PASS\n";
}
