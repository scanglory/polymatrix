#include "Engine.h"
#include <iostream>
#include <random>
#include <stdexcept>

int main() {
  std::mt19937 gen(683);
  std::uniform_real_distribution<float> level(-16,16), rail(.15f,1.2f), knee(.25f,.95f);
  double worst=0;
  MixerModel::Integral integrator;
  float prev=0;
  for(int n=0;n<3000;++n) {
    MixerModel::Curve c=n%3 ? MixerModel::Curve{rail(gen),rail(gen),knee(gen)}
                            : MixerModel::Curve{};
    auto shape=[&](float x) { return c.knee ? MixerModel::shape(x,c) : std::tanh(x); };
    float x=n%5==0 ? prev : n%5==1 ? prev+1.e-6f : level(gen);
    float actual=integrator.process(x,c);
    if(!std::isfinite(actual) || std::abs(actual)>1.201f)
      throw std::runtime_error("invalid area");
    double target=0;
    constexpr int count=4096;
    for(int j=0;j<count;++j)
      target+=shape(float(prev+(double(x)-prev)*(j+.5)/count));
    worst=std::max(worst,std::abs(actual-target/count));
    if(x==prev && actual!=shape(x)) throw std::runtime_error("DC gain");
    prev=x;
  }
  if(worst>1.e-5) throw std::runtime_error("integral error");
  std::cout<<"3000 curve changes, near-equal inputs and exact DC, max integration error "<<worst<<" PASS\n";
  for(int rate : {44100,48000,96000}) {
    Engine e(rate,.155f);
    e.drive=7;
    e.wave=4;
    e.on(88);
    for(int n=0;n<rate;++n) {
      if(n%307==0) e.hqDrive=!e.hqDrive;
      if(n%503==0) e.asymmetric=float(gen()%3)*.5f;
      if(n%743==0) e.mixerCurve={rail(gen),rail(gen),knee(gen)};
      float last=e.driveBlend;
      auto out=e.tick();
      if(!std::isfinite(out[0]+out[1]+e.mixTap) || std::abs(e.mixTap)>1.6f ||
         (n>0 && std::abs(e.driveBlend-last)>.006f)) throw std::runtime_error("switch");
    }
    std::cout<<rate<<" Hz drive and curve automation, bounded fade PASS\n";
  }
}
