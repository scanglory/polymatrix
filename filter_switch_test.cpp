#include "Engine.h"
#include <cassert>
#include <cstdio>

int main() {
  for (int sr : {44100, 48000, 96000}) {
    int cases = 0;
    float worst = 0;
    for (int from = 0; from < 3; ++from)
      for (int to = 0; to < 3; ++to)
        for (int cable : {0, 9}) {
          if (from == to) continue;
          Engine original(sr), changed(sr), fresh(sr);
          for (auto *e : {&original, &changed, &fresh}) {
            e->route = from;
            e->jack[2] = cable;
            e->jack[3] = 9;
            e->jack[4] = 10;
            e->cutoff = 740;
            e->res = .45f;
            e->spacing = -.55f;
            e->on(52);
            for (int i = 0; i < 2537; ++i) e->tick();
          }
          changed.route = to;
          // Bring up the second topology with cold filter state and the
          // same running oscillator history as the switched instrument.
          fresh.otherRoute = to;
          fresh.routeAmount = 1;
          const int length = int(sr*.006f);
          for (int i = 0; i <= length; ++i) {
            auto before = original.tick();
            auto output = changed.tick();
            fresh.tick();
            for (int k=0; k<2; ++k) {
              float error = std::abs(changed.vcfTap[k]-original.vcfTap[k]);
              if (i==0) {
                worst = std::max(worst,error);
                assert(error<1.e-6f && output[k]==before[k]);
              }
              if (i==length) assert(std::abs(changed.vcfTap[k]-fresh.vcfTap[k])<.0001f);
              assert(std::isfinite(output[k]));
            }
          }
          ++cases;
        }
    std::printf("%d Hz %d filter transitions, first sample tap error %g PASS\n",sr,cases,worst);
  }
}
