// Offline comparison only. Same engine input, same controls, different ladder equations.
#include "Engine.h"
#include <cassert>
#include <iostream>
#include <vector>

int main() {
  constexpr int rate=48000, frames=180000;
  struct Event { int sample,note,gate; };
  std::vector<Event> events;
  Event event{};
  while(std::cin>>event.sample>>event.note>>event.gate) {
    assert(event.sample>=0 && event.sample<frames && event.note>=0 && event.note<128);
    assert(events.empty() || event.sample>=events.back().sample);
    events.push_back(event);
  }
  assert(!events.empty());
  std::vector<float> mixer(frames);
  for(int model:{1,2}) {
    Engine e(rate,.155f);
    e.factor=4;
    e.candidate=model;
    e.drive=5;
    e.hqDrive=true;
    e.asymmetric=true;
    e.cutoff=460;
    e.res=.8f;
    e.envAmount=2.6f;
    e.contour.curved=e.amp.curved=true;
    e.contour.decay=.26f;
    e.contour.sustain=.16f;
    e.amp.release=.12f;
    auto next=events.begin();
    for(int i=0;i<frames;++i) {
      while(next!=events.end() && next->sample==i) {
        if(next->gate) e.on(next->note);
        else e.off(next->note);
        ++next;
      }
      auto y=e.tick();
      if(model==1) mixer[i]=e.mixTap;
      else assert(mixer[i]==e.mixTap);
      for(int side:{0,1}) {
        assert(std::isfinite(y[side]));
        std::cout.write(reinterpret_cast<const char*>(&y[side]),sizeof(float));
      }
    }
  }
  return std::cout.good()?0:1;
}
