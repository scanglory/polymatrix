#include "Engine.h"
#include <cassert>
#include <cstdio>

int main() {
  for (int sr : {44100,48000,96000}) {
    for (int a = 0; a < 3; ++a)
      for (int b = 0; b < 3; ++b) {
        Engine left(sr),right(sr),blend(sr);
        left.route = a;
        right.route = b;
        blend.route = a;
        blend.otherRoute = b;
        blend.routeAmount = .37f;
        for (auto *e : {&left,&right,&blend}) {
          e->candidate = 1;
          e->factor = 4;
          e->res = .65f;
          e->res2 = .23f;
          e->spacing = 1.1f;
          e->cutoff = 540;
          e->on(45);
        }
        for (int i = 0; i < 4096; ++i) {
          left.tick();
          right.tick();
          blend.tick();
          for (int k=0; k<2; ++k) {
            float expected = std::lerp(left.vcfTap[k],right.vcfTap[k],.37f);
            assert(std::abs(blend.vcfTap[k]-expected)<1.e-6f);
          }
        }
        // Reversing the macro during its slew must preserve filter history.
        for (int i=0;i<4096;++i) {
          blend.routeAmount = (i/127)%2;
          auto x=blend.tick();
          assert(std::isfinite(x[0]+x[1]));
        }
        blend.routeAmount=0;
        blend.otherRoute=blend.route;
        for (int i=0;i<sr/100;++i) blend.tick();
        assert(blend.voiceActive(0));
      }
    Engine::ADSR env{.002f,.04f,.1f,.2f,true};
    env.morphing = true;
    float dt = 1.f/sr;
    env.start(dt);
    while (env.stage==Engine::ADSR::rise) env.next(dt);
    env.sustain=.9f;
    while (env.stage==Engine::ADSR::fall) env.next(dt);
    assert(std::abs(env.value-.1f)<.001f);
    for (int i=0;i<sr/20;++i) env.next(dt);
    assert(std::abs(env.value-.9f)<.001f);
    printf("%d Hz nine topology pairs, independent tap sums, rapid reversal and sustain transition PASS\n",sr);
  }
}
