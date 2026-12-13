#include "Engine.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using CV = ControlVoltage;

int main() {
  for (int rate : {44100, 48000, 96000}) {
    for (int row = 0; row < 6; ++row) {
      Engine e(rate);
      e.mod.auxHz = 4;
      e.stepInput = Engine::firstClockRow + row;
      e.modSync = Engine::firstSyncRow + row;
      e.delayClock.source = DelayClock::firstRow + row;
      e.delayClock.division = 5;
      e.cv.atten[row] = {CV::auxSquare,CV::dc,CV::open,1};
      e.arp.enable(e,true);
      e.arp.press(e,48,.8f);
      e.arp.press(e,67,.8f);
      int edges = 0;
      bool high = false;
      for (int i=0; i<rate; ++i) {
        bool now = e.cv.output[row] > .36f;
        auto y = e.tick();
        assert(std::isfinite(y[0]+y[1]));
        assert(e.mod.syncHigh == now);
        if (now && !high) {
          assert(std::abs(i-1-edges*rate/4)<=1);
          assert(e.arp.sounding == (edges%2 ? 67 : 48));
          ++edges;
        }
        high = now;
      }
      assert(edges==4 && e.delayClock.synced && std::abs(e.delayClock.base[1]-250)<.03);
      e.resetInput = Engine::firstClockRow + row;
      e.cv.atten[row].source = CV::dc;
      e.cv.atten[row].amount = .3f;
      e.tick();
      e.tick();
      assert(e.arp.resetHigh && e.arp.sounding==48);
      e.runInput = Engine::firstClockRow + row;
      for (float amount : {.05f,.3f,.8f,.3f,.05f}) {
        bool prior = e.runHigh;
        e.cv.atten[row].amount = amount;
        e.tick();
        e.tick();
        assert(e.arp.active == (amount>.36f || (amount>.1f && prior)));
      }
      e.delayClock.source=0;
      e.runInput=e.resetInput=e.modSync=e.stepInput=0;
      e.tick();
      assert(!e.cv.firstUsed() && !e.arp.external && !e.delayClock.synced);
    }
    Engine v(rate);
    v.cv.atten[0].amount=.6f;
    v.cv.atten[1].amount=.1f;
    v.tick();
    assert(std::abs(v.cv.output[1]-.7f)<1.e-5);
    for (int *jack : {&v.modSync,&v.stepInput,&v.runInput,&v.resetInput,&v.delayClock.source}) {
      *jack = jack == &v.modSync ? Engine::firstSyncRow :
              jack == &v.delayClock.source ? DelayClock::firstRow : Engine::firstClockRow;
      v.tick();
      assert(v.cv.output[1]==.1f);
      *jack=0;
      v.tick();
      assert(std::abs(v.cv.output[1]-.7f)<1.e-5);
    }
    v.arp.enable(v,true);
    v.arp.press(v,60,.8f);
    v.cv.atten[0].amount=0;
    v.tick(); // Clear the preceding DC sample before connecting.
    v.stepInput=Engine::firstClockRow;
    v.clockPPQN=1;
    for(int i=0;i<rate/8;++i){
      v.midiEdge=true;
      v.tick();
      assert(!v.pulseClock.armed);
    }
    v.cv.atten[0]={CV::auxSquare,CV::dc,CV::open,1};
    v.mod.auxHz=2;
    for(int i=0;i<rate*2;++i) v.tick();
    assert(std::abs(v.pulseClock.quarterMs(rate)-500)<.05);
    printf("%d Hz all 30 clock routes, rising edges, reset, run hysteresis, delay, disconnect, MIDI isolation and PPQN PASS\n",rate);
  }
}
