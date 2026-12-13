#include "Engine.h"
#include <cassert>
#include <iostream>

using C = ControlVoltage;
using A = Arpeggiator;
static void connect(Engine &e) {
  int rows[] = {C::keyboard, C::keyPitch, C::velocity, C::stepGate,
                C::stepPitch, C::stepVelocity};
  for (int i = 0; i < 6; i++)
    e.cv.atten[i] = {rows[i], C::dc, C::cut1, 1};
}
struct Triplet {
  int gate, key;
  float level;
};
static void check(Engine &e, Triplet keyboard, Triplet step, bool playing) {
  assert(e.arp.patternPlaying() == playing);
  if (!playing && (e.mirrorMode == Engine::keysToSteps ||
                   e.mirrorMode == Engine::followActive))
    step = keyboard;
  if (playing && (e.mirrorMode == Engine::stepsToKeys ||
                  e.mirrorMode == Engine::followActive))
    keyboard = step;
  int i = 0;
  for (auto source : {keyboard, step}) {
    assert(e.cv.output[i++] == source.gate);
    assert(std::abs(e.cv.output[i++] - (source.key - 60.f) / 60.f) < 1.e-6);
    assert(std::abs(e.cv.output[i++] - source.level) < 1.e-6);
  }
}

int main() {
  for (int rate : {44100, 48000, 96000}) {
    for (int mode = Engine::separateCV; mode <= Engine::followActive; ++mode) {
      for (bool only : {false,true}) {
        Engine e(rate);
        connect(e);
        e.mirrorMode = mode;
        auto &a = e.arp;
        SequenceBank bank;
        a.bank = &bank;
        bank.slots[0].append(49 | (uint64_t(95) << 41));
        bank.slots[0].append(Sequence::tie);
        bank.slots[0].append(0);
        bank.slots[0].append(56 | (uint64_t(28) << 41));
        const Triplet idle{0,60,0}, live{1,67,.25f}, bass{1,48,95.f/127},
                      rest{0,48,95.f/127}, high{1,55,28.f/127};
        a.press(e,67,.25f);
        a.press(e,72,.75f);
        e.tick();
        check(e,{1,72,.75f},idle,false);
        a.lift(e,72);
        e.tick();
        check(e,live,idle,false);
        a.configure(e,1,true,A::independent,only);
        e.tick();
        check(e,live,idle,false); // Empty pattern
        a.configure(e,0,true,A::independent,only);
        e.stepInput=1;
        e.tick();
        check(e,live,idle,false); // Before first clock
        for (auto expected : {bass,bass,rest,high}) {
          e.external[0]=1;
          e.tick();
          check(e,live,expected,true);
          if (expected.key == 55) break;
          e.external[0]=0;
          for (int i=1; i<rate/10; i++) e.tick();
        }
        a.lift(e,67);
        e.tick();
        check(e,{0,67,.25f},high,true);
        a.configure(e,0,false,A::independent,only);
        e.tick();
        check(e,{0,67,.25f},{0,55,28.f/127},false);
      }
      Engine arp(rate);
      connect(arp);
      arp.mirrorMode=mode;
      arp.arp.enable(arp,true);
      arp.arp.press(arp,48,.5f);
      arp.arp.press(arp,72,.75f);
      arp.tick();
      check(arp,{1,72,.75f},{1,48,.5f},true);
      for (int i=0;i<rate/10;++i) arp.tick();
      check(arp,{1,72,.75f},{0,48,.5f},true);
    }
    std::cout << rate << " Hz CV pitch, velocity and gate, 4 modes, empty slot, external wait, ties, rests, CV only, release and arp PASS\n";
  }
}
