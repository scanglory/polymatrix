#include "Engine.h"
#include <cassert>
#include <complex>
#include <cstdio>
#include <vector>

int main() {
  std::puts("rate,model,level,resonance,mixer_220_db,mixer_880_db,filter_220_db,filter_880_db,relative_peak_db");
  for(int sr:{44100,48000,96000}) for(float level:{.2f,.5f,.8f,1.f}) {
    std::vector<float> input;
    for(int model:{1,2}) for(float resonance:{0.f,.8f,.95f}) {
      Engine e(sr,.155f);
      e.factor=4;
      e.candidate=1;
      e.stageSaturation=model==2;
      e.drive=4;
      e.hqDrive=true;
      e.asymmetric=1;
      e.cutoff=880;
      e.res=resonance;
      e.count=1;
      e.gain={level,0,0,0};
      e.detune=0;
      e.on(57);
      std::complex<double> amps[4]{};
      for(int i=0;i<sr;++i) {
        e.tick();
        if(model==1 && resonance==0) input.push_back(e.mixTap);
        else assert(input[i]==e.mixTap);
        if(i<sr/2) continue;
        for(int j=0;j<2;++j) {
          auto phase=std::polar(1.,-2*std::numbers::pi*(j?880:220)*i/sr);
          amps[j]+=phase*double(e.mixTap);
          amps[2+j]+=phase*double(e.vcfTap[0]);
        }
      }
      double db[4];
      for(int j=0;j<4;++j) {
        db[j]=20*std::log10(std::abs(amps[j])*4/sr);
        assert(std::isfinite(db[j]) && db[j]>-110);
      }
      double contrast=(db[3]-db[1])-(db[2]-db[0]);
      std::printf("%d,%d,%.2f,%.2f,%.3f,%.3f,%.3f,%.3f,%.3f\n",sr,model,level,resonance,db[0],db[1],db[2],db[3],contrast);
    }
  }
}
