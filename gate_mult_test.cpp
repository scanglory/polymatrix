#include "Engine.h"
#include <cassert>
#include <cstdio>
using CV=ControlVoltage;
constexpr int filter=CV::gateBase+1, amp=filter+1;
int main() {
  CV::Inputs in{};
  in[CV::dc]=1;
  for(int row=0;row<6;++row)
    for(int dest=0;dest<2;++dest)
      for(int group:{0,4}) {
        CV cv;
        std::array<int,8> sockets{};
        sockets[group]=filter+dest;
        cv.connectMults(sockets);
        assert(cv.gateFor(dest)==CV::keys);
        sockets[group+1]=row+1;
        cv.connectMults(sockets);
        assert(cv.gateFor(dest)==CV::multFilter+dest && cv.gateFor(1-dest)==CV::keys);
        for(float gain:{-.9f,0.f,.2875f,.2876f,1.f}) {
          cv.atten[row].amount=gain;
          cv.process(in,1);
          assert(cv.high(cv.gateFor(dest),in)==(gain>.2875f));
        }
      }
  CV cv;
  cv.atten[0].amount=.2f;
  cv.atten[1].amount=.2f;
  cv.connectMults({1,filter,amp,1,1,2,amp,amp});
  cv.process(in,1);
  assert(cv.gateSum(0)==.2f && cv.gateSum(1)==.4f);
  cv.atten[1].amount=-.2f;
  cv.process(in,1);
  assert(cv.gateSum(1)==0);
  puts("24 row / gate / mult combinations, threshold, duplicate and polarity PASS");
  for(int sr:{44100,48000,96000}) {
    Engine e(sr);
    e.amp.curved=e.contour.curved=true;
    e.cv.connectMults({1,filter,amp});
    e.on(57);
    for(int n=0;n<sr/20;++n) e.tick();
    assert(e.contour.value==0 && e.amp.value==0);
    e.cv.connectMults({});
    e.tick();
    assert(e.contour.value>0 && e.amp.value>0);
    e.cv.atten[0].amount=1;
    e.cv.connectMults({1,filter,amp});
    for(int n=0;n<sr/10;++n) e.tick();
    e.off(57);
    for(int n=0;n<sr/2;++n) e.tick();
    assert(e.amp.value>.7 && e.contour.value>.2);
    e.cv.connectMults({});
    for(int n=0;n<sr/2;++n) e.tick();
    assert(e.amp.value==0 && e.contour.value==0);
    for(int i:{0,1}) {
      e.cv.atten[0].source=CV::filterEnd+i;
      e.cv.connectMults({1,filter+i});
      auto &env=i ? e.amp : e.contour;
      int peaks=0;
      for(int n=0;n<sr;++n) {
        e.tick();
        if(env.value==1) ++peaks;
      }
      assert(peaks>=4 && peaks<=6);
      e.cv.connectMults({});
      for(int n=0;n<sr/2;++n) e.tick();
    }
    // An idle end source with zero gain must never stretch an unrelated pulse.
    e.cv.atten[0]={CV::ampEnd,CV::dc,0,0};
    e.cv.atten[1]={CV::dc,CV::dc,0,1};
    e.cv.connectMults({1,2,amp});
    e.tick();
    assert(e.amp.stage==Engine::ADSR::rise);
    e.cv.atten[1].amount=0;
    e.tick();
    assert(e.amp.stage!=Engine::ADSR::rise);
    // Repatch with keys held and released, then verify both envelopes recover.
    for(int k=0;k<1024;++k) {
      if(k%16==0) e.on(57);
      if(k%16==8) e.off(57);
      e.cv.atten[0].amount=k%3==0 ? 1.f : -.5f;
      e.cv.atten[1].amount=k%5==0 ? 1.f : 0.f;
      e.cv.connectMults({1,k%4 ? filter : 0,k%7 ? amp : 0,0,
                         2,k%2 ? filter : 0,k%3 ? amp : 0,0});
      for(int j=0;j<37;++j)
        for(float sample:e.tick()) assert(std::isfinite(sample) && std::abs(sample)<1);
    }
    e.cv.connectMults({});
    for(int n=0;n<sr;++n) e.tick();
    assert(e.amp.value==0 && e.contour.value==0);
    printf("%d Hz 1024 live repatches, silent end input and idle recovery PASS\n",sr);
    printf("%d Hz silent override, held restore, release and full self-loop attacks PASS\n",sr);
  }
}
