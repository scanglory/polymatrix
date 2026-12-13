#include "Engine.h"
#include <cassert>
#include <cstdio>
int main(){
  for(int rate:{44100,48000,96000}){
    float maxStep=0, peak=0;
    for(int mode:{0,1,2}){
      Engine e(rate);
      e.candidate=1;
      e.factor=4;
      e.route=mode;
      e.cutoff=880;
      e.drive=6;
      e.res=.8;
      e.on(57);
      for(int i=0;i<rate/10;++i) e.tick();
      auto other=e, abrupt=e; abrupt.candidate=2; float fast=0,slow=0;
      other.stageSaturation=true;
      bool changed=false;
      for(int i=0;i<rate/8;++i){
        auto y=e.tick(),z=other.tick();
        assert(e.mixTap==other.mixTap);
        float d=std::abs(z[0]-y[0]);
        auto hard=abrupt.tick();
        if(i<32){fast=std::max(fast,std::abs(hard[0]-y[0])); slow=std::max(slow,d);}
        changed |= d>.0001f;
      }
      std::printf("mode %d smooth %.7f abrupt %.7f\n",mode,slow,fast);
      assert(slow < fast * .2f);
      assert(changed && other.stageMix==1);
      other.stageSaturation=false;
      for(int i=0;i<rate/8;++i) other.tick();
      assert(other.stageMix==0);
      e.wideFilter=e.resonanceBoost=true;
      e.res=1;
      for(int i=0;i<rate;++i){
        if(i%997==0) e.stageSaturation=!e.stageSaturation;
        if(i%4319==0) e.route=(e.route+1)%3;
        e.cutoff=20.f*std::pow(900.f,float(i)/rate);
        float prev=e.stageMix;
        auto y=e.tick();
        maxStep=std::max(maxStep,std::abs(e.stageMix-prev));
        for(float v:{y[0],y[1],e.vcfTap[0],e.vcfTap[1]}){
          assert(std::isfinite(v) && std::abs(v)<2);
          peak=std::max(peak,std::abs(v));
        }
      }
    }
    assert(maxStep<.006f);
    std::printf("%d Hz all routes, unchanged mixer, transition, settled endpoints and boosted sweep PASS peak %.4f max depth step %.6f\n",rate,peak,maxStep);
  }
}
