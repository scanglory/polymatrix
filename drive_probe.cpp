#include "Engine.h"
#include <chrono>
#include <fstream>
#include <iostream>

// A common 37 Hz grid separates ordinary mixing products from most aliases.
int main() {
  std::ofstream out("build/drive-probe.f32",std::ios::binary);
  std::cout<<"rate,source,curve,drive,hq,core_pct\n";
  for(int rate : {44100,48000,96000})
    for(int source : {0,1,2,3})
      for(int curve : {0,1})
        for(int drive : {1,7})
          for(int hq : {0,1}) {
            Engine e(rate,.155f);
            e.candidate=1;
            e.factor=4;
            e.drive=drive;
            e.asymmetric=curve;
            e.hqDrive=hq;
            e.wave=source==0 ? 3 : source==3 ? 0 : 4;
            e.spacing=e.detune=0;
            e.cutoff=16000;
            constexpr int ratios[]{11,14,17,21};
            for(int i=0;i<4;++i) {
              if(source==0 && i) e.gain[i]=0;
              float freq=source==0 ? 7013.f : 37.f*ratios[i]*(source==1 ? 1 : 4);
              e.cents[i]=1200*std::log2(freq/440.f)-100*i;
              e.on(69+i);
            }
            for(int i=0;i<rate/4;++i) e.tick();
            std::vector<float> data(rate*2);
            auto start=std::chrono::steady_clock::now();
            for(int i=0;i<rate;++i) {
              data[2*i+1]=e.tick()[0];
              data[2*i]=e.mixTap;
            }
            double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
            std::cout<<rate<<','<<source<<','<<curve<<','<<drive<<','<<hq<<','<<seconds*100<<'\n';
            out.write(reinterpret_cast<const char*>(data.data()),data.size()*sizeof(float));
          }
  return out.good()?0:1;
}
