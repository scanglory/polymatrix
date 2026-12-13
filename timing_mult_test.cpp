#include "Engine.h"
#include <cassert>
#include <cstdio>
using CV=ControlVoltage;
constexpr int syncIn=CV::timingBase+1, step=syncIn+1, reset=step+1, run=reset+1, echo=run+1;
int main() {
  CV cv;
  for (int i=0;i<5;++i) {
    for (int a=1;a<=6;++a) for (int b=1;b<=6;++b) {
      int dest=syncIn+i;
      cv.connectMults({a,dest,a,dest,b,dest,a,dest});
      cv.output={1,2,4,8,16,32};
      int id=cv.timingSource(i,4,0);
      assert(cv.timingSignal(id-4)==float((1<<(a-1)) | (1<<(b-1))));
      cv.connectMults({dest,dest,0,0,0,0,0,0});
      assert(cv.timingSource(i,4,8)==8);
    }
  }
  for(int rate:{44100,48000,96000}) {
    Engine e(rate);
    e.cv.connectMults({4,step,echo,syncIn,5,reset,run,0});
    e.cv.atten[3]={CV::auxSquare,CV::dc,CV::open,1};
    e.cv.atten[4]={CV::dc,CV::dc,CV::open,1};
    e.mod.auxHz=4;
    e.modSync=e.cv.timingSource(0,Engine::firstSyncRow,0);
    e.stepInput=e.cv.timingSource(1,Engine::firstClockRow,0);
    e.resetInput=e.cv.timingSource(2,Engine::firstClockRow,0);
    e.runInput=e.cv.timingSource(3,Engine::firstClockRow,0);
    e.delayClock.source=e.cv.timingSource(4,DelayClock::firstRow,0);
    e.delayClock.division=5;
    int edges=0;
    bool high=false;
    for(int n=0;n<rate;++n) {
      bool square=e.cv.output[3]>.36f;
      e.tick();
      assert(e.mod.syncHigh==square && e.clockHigh==square);
      if(n>0) assert(e.arp.active && e.arp.resetHigh);
      if(square && !high) ++edges;
      high=square;
    }
    assert(edges==4 && e.delayClock.synced && std::abs(e.delayClock.base[1]-250)<.03);
    e.cv.atten[4].amount=0;
    e.tick();
    e.tick();
    assert(!e.arp.active && !e.arp.resetHigh);
    e.cv.connectMults({4,5,echo,step,0,0,0,0});
    e.delayClock.source=e.cv.timingSource(4,DelayClock::firstRow,0);
    e.stepInput=e.cv.timingSource(1,Engine::firstClockRow,0);
    e.tick();
    assert(!e.delayClock.synced && e.pulseClock.period==0);
    std::printf("%d Hz shared square, 4 edges, 250 ms delay, run/reset release and repatch PASS\n",rate);
  }
}
