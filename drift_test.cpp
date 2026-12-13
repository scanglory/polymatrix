#include "OscillatorDrift.h"
#include <cassert>
#include <cstdio>

int main() {
  OscillatorDrift a,b,c;
  constexpr int count=60000;
  double sum[4]{},squares[4]{},diff[4]{};
  float prev[4]{};
  for(int t=0;t<count;++t) {
    for(int j=0;j<441;++j) a.tick(44100);
    for(int j=0;j<480;++j) b.tick(48000);
    for(int j=0;j<960;++j) c.tick(96000);
    for(int i=0;i<4;++i) {
      float x=a.value(i,44100);
      assert(std::abs(x)<1);
      assert(std::abs(x-b.value(i,48000))<1e-5f);
      assert(std::abs(x-c.value(i,96000))<1e-5f);
      if(t) assert(std::abs(x-prev[i])<.05f);
      prev[i]=x;
      sum[i]+=x;
      squares[i]+=double(x)*x;
      diff[i]+=std::abs(x-a.value((i+1)%4,44100));
    }
  }
  for(int i=0;i<4;++i) {
    double mean=sum[i]/count,rms=std::sqrt(squares[i]/count);
    std::printf("Osc %d mean %.4f RMS %.4f mean distance to next %.4f\n",
                i+1,mean,rms,diff[i]/count);
    assert(std::abs(mean)<.15 && rms>.2 && rms<.8 && diff[i]/count>.1);
  }
  std::puts("600 seconds at 44.1, 48 and 96 kHz sampled every 10 ms PASS");
}
