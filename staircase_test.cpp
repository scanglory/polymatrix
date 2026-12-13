#include "Engine.h"
#include <iostream>
#include <stdexcept>
#include <string>

using CV = ControlVoltage;
static void check(bool ok, const char *what, int n) {
  if (!ok) throw std::runtime_error(std::string(what)+" at sample "+std::to_string(n));
}
static void prepare(Engine &e) {
  e.mod.rateHz = 1.375f;
  e.mod.mainShape = 4;
  e.cv.atten[0] = {CV::mainLfo, CV::dc, CV::open, 1};
  e.arp.stepHz = 8;
}
static void verify(Engine &e, int sr, int n, bool sample, float &held) {
  e.tick();
  check(e.arp.sampleEdge==sample,"sample clock edge",n);
  if (sample) {
    const auto phase = std::fmod(1.375 * n / sr, 1.);
    held = float(1 - 4*std::abs(phase - .5));
  }
  check(std::abs(e.cv.output[0]-held)<2.e-5f,"triangle not held to clock",n);
}
int main() {
  for (int sr : {44100,48000,96000}) {
    for (int mode=0;mode<4;++mode) {
      Engine e(sr);
      prepare(e);
      e.arp.lockGrid = mode==2;
      e.arp.swing = .625;
      if(mode!=0) e.arp.enable(e,true);
      float held=0;
      int start=sr/19;
      for (int n=0;n<sr;++n) {
        if(mode && n==start) e.arp.press(e,57,.8f);
        if(mode==3 && n==sr/2) e.arp.lift(e,57);
        int origin = (mode==1 || mode==3) && n>=start ? start : 0;
        const int tick=(n-origin)*32;
        // A pair lasts eight 32nds, with the offbeat on the fifth.
        const auto crossed=[&](int offset) {
          int position=tick-offset*sr;
          return position>=0 && position%(8*sr)<32;
        };
        verify(e,sr,n,crossed(0)||crossed(5),held);
      }
    }
    std::cout<<sr<<" Hz swing, idle, keyed restart, locked grid and release PASS"<<std::endl;
    for (int source : {1,2,4}) {
      Engine e(sr);
      prepare(e);
      e.stepInput=source;
      e.resetInput=2;
      if(source==4) e.cv.atten[0]={CV::externalL,CV::dc,CV::open,1};
      e.cv.atten[2]={CV::mainLfo,CV::dc,CV::open,1};
      e.arp.enable(e,true);
      e.arp.press(e,57,.8f);
      float held=-1;
      for(int n=0;n<sr;n++) {
        bool pulse=n==77 || n==sr/7 || n==sr/3;
        bool reset=source!=2 && n==sr/4;
        e.external={float(source!=2 && pulse),float(source==2 ? pulse : reset)};
        e.tick();
        int at=n-int(source==4);
        const bool edge=at==77 || at==sr/7 || at==sr/3 || reset;
        check(e.arp.sampleEdge==edge,"external edge",n);
        if(edge) check(e.arp.rateLight(),"missed indicator pulse",n);
        if(n>sr/2) check(!e.arp.rateLight(),"stale indicator after clock loss",n);
        if (edge)
          held=float(1-4*std::abs(std::fmod(1.375*n/sr,1.)-.5));
        check(std::abs(e.cv.output[2]-held)<2.e-5f,"external edge, reset or loss",n);
      }
    }
    std::cout<<sr<<" Hz uneven external pulses, utility latency, reset and clock loss PASS"<<std::endl;
    for(bool midi : {false,true}) {
      Engine e(sr);
      prepare(e);
      e.stepInput=midi?0:1;
      e.followMidi=midi;
      e.clockPPQN=24;
      e.arpDivision=3;
      int period=sr/48;
      float held=-1;
      for(int n=0;n<sr;n++) {
        bool pulse=n%period==0 && n<=period*24;
        e.midiEdge=midi && pulse;
        e.external[0]=!midi && pulse;
        verify(e,sr,n,n%(6*period)==0 && n<=period*24,held);
      }
    }
    {
      Engine e(sr);
      prepare(e);
      SequenceBank bank;
      e.arp.bank=&bank;
      bank.slots[0].append(58 | (uint64_t(8)<<32));
      bank.slots[0].append(0);
      bank.slots[0].append(63);
      bank.slots[0].append(Sequence::tie);
      e.arp.configure(e,0,true,Arpeggiator::independent);
      float held=0;
      for(int n=0;n<sr;n++)
        verify(e,sr,n,(8*n)%sr<8,held);
      check(!e.arp.rateLight(),"pulse spacing",sr-1);
    }
    {
      Engine e(sr);
      prepare(e);
      e.mod.rateHz=e.mod.auxHz=2;
      e.cv.values[CV::mainRate]=e.cv.values[CV::auxRate]=1;
      for(int n=0;n<sr/4;n++) {
        e.cv.values[CV::mainRate]=e.cv.values[CV::auxRate]=1;
        e.tick();
        check(e.mod.mainLight() && e.mod.auxLight(),"CV rate indicator",n);
      }
    }
    std::cout<<sr<<" Hz rests, ties, ratchets and CV-driven rate lights PASS"<<std::endl;
    std::cout<<sr<<" Hz MIDI and audio 24 PPQN divided without held keys PASS"<<std::endl;
  }
}
