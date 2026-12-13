#include "Engine.h"
#include <cassert>
#include <iostream>

using CV = ControlVoltage;

int main() {
  for (int sr : {44100, 48000, 96000}) {
    for (int ppqn : PulseClock::resolutions) {
      if (!ppqn) continue;
      Engine e(sr);
      e.arp.stepHz = 8;
      e.arpDivision = 3;
      e.clockOut.ppqn = ppqn;
      e.clockOut.continuous = true;
      auto &u = e.cv.atten;
      u[0] = {CV::clockPulse, CV::dc, CV::open, 1};
      u[1] = {CV::dc, CV::rowOut1, CV::open, 0};
      u[2] = {CV::rowOut6, CV::dc, CV::open, -1};
      u[5] = {CV::rowOut2, CV::dc, CV::open, .5f};
      float a=0,b=0,c=0;
      int edges=0;
      for (int i=0;i<sr/2;i++) {
        e.tick();
        auto &v=e.cv.output;
        assert(v[0]==float(e.clockOut.high));
        assert(v[1]==a && v[5]==b*.5f && v[2]==-c);
        edges += v[0] && !a;
        a=v[0]; b=v[1]; c=v[5];
      }
      assert(edges==ppqn);
      e.clockOut.continuous=false;
      for (int i=0;i<4;i++) e.tick();
      for(float value:e.cv.output) assert(value==0);
      u[1]={CV::dc,CV::dc,CV::open,0};
      u[0]={CV::dc,CV::dc,CV::open,.75f};
      e.tick();
      assert(e.cv.output[1]==.75f);
      u[3]={CV::rowOut1,CV::dc,CV::open,0};
      e.tick();
      assert(e.cv.output[1]==0);
      u[3]={};
      e.tick();
      assert(e.cv.output[1]==.75f);
    }
    std::cout<<sr<<" Hz all clock rates, four-stage chain, reverse links, stopped tails, silent patch and normal restore PASS\n";
  }
  Engine e(48000);
  auto &u=e.cv.atten;
  u[0]={CV::dc,CV::dc,CV::open,1};
  u[1]={CV::rowOut2,CV::dc,CV::open,1};
  u[2]={CV::rowOut5,CV::dc,CV::open,-1};
  u[4]={CV::rowOut3,CV::dc,CV::open,1};
  e.cv.output[4]=.5f;
  for(int n=0;n<48000;++n) {
    e.tick();
    assert(e.cv.output[1]==(n ? 2.f : 1.f));
    assert(std::abs(e.cv.output[2])+std::abs(e.cv.output[4])==.5f);
  }
  std::cout<<"Self and mutual feedback remain bounded for 48000 samples PASS\n";
}
