#include "Arpeggiator.h"
#include <cassert>
#include <iostream>
#include <random>
#include <set>

struct Keys {
  std::set<int> held;
  float velocity = 0;
  void on(int n) { held.insert(n); }
  void off(int n) { assert(held.erase(n) == 1); }
};

int main() {
  using A = Arpeggiator;
  SequenceBank bank;
  Sequence &s = bank.slots[0];
  s.append(0);
  s.append(49 | (uint64_t(56) << 8) | (uint64_t(90) << 41));
  s.append(Sequence::tie);
  s.append(61 | (uint64_t(2) << 32));
  Keys v;
  A a;
  a.bank = &bank;
  a.stepHz = 10;
  a.gate = .5;
  auto tick = [&](int n) {
    while (n-- > 0)
      a.tick(v, 1000);
  };
  a.configure(v, 0, true, A::firstNote);
  a.press(v, 67, .8f);
  tick(101);
  assert((v.held == std::set<int>{67, 74}) && a.lastVelocity == 90 / 127.f);
  tick(150);
  assert(v.held.empty());
  a.lift(v, 67);
  a.configure(v, 0, true, A::independent);
  tick(100);
  assert(v.held.empty() && bank.playhead == 0);
  a.press(v, 48, .9f);
  tick(1);
  assert((v.held == std::set<int>{48, 55}));
  a.lift(v, 48);
  assert(v.held.count(48));
  a.press(v, 55, .7f);
  tick(150);
  assert((v.held == std::set<int>{55}));
  tick(50);
  assert(v.held.count(60) && bank.playhead == 3);
  tick(25);
  assert(!v.held.count(60));
  tick(25);
  assert(v.held.count(60));
  a.configure(v, 0, true, A::independent, true);
  const float prior = v.velocity;
  assert((v.held == std::set<int>{55}));
  tick(101);
  assert(a.sounding == 55 && a.clockGate() && a.lastPitch == -5 / 60.f &&
         v.velocity == prior);
  a.lift(v, 55);
  assert(v.held.empty() && a.sounding == 55);
  tick(500);
  assert(v.held.empty());
  a.configure(v, 0, true, A::independent);
  tick(101);
  a.panic(v);
  tick(500);
  assert(v.held.empty() && !a.running() && bank.playhead == -1);
  a.enable(v, false);
  a.enable(v, true);
  tick(101);
  assert(v.held.size() == 2);
  a.configure(v, -1, true, A::independent, true);
  a.press(v, 60, .9f);
  a.press(v, 64, .7f);
  tick(101);
  assert(a.sounding == 64 && (v.held == std::set<int>{60, 64}));
  a.configure(v, -1, true);
  assert(v.held.empty());
  tick(1);
  assert((v.held == std::set<int>{60}));
  a.enable(v, false);
  a.lift(v, 60);
  a.lift(v, 64);
  assert(v.held.empty());
  std::cout << "Leading rest, chord transpose, overlap ownership, ties, "
               "ratchets, CV, panic and live mode changes PASS\n";

  // Compare the audible notes against the union of live and generated
  // owners. Use one-note steps here so the reported step pitch is sufficient.
  SequenceBank stress;
  for (int n : {48, 50, 52, 55, 57, 59, 60, 64})
    stress.slots[1].append(n + 1);
  stress.slots[1].append(0);
  A seq;
  seq.bank = &stress;
  seq.stepHz = 25;
  std::set<int> live;
  std::mt19937 random(32);
  for (int frame = 0; frame < 120000; ++frame) {
    int key = 48 + int(random() % 17);
    switch (random() % 150) {
    case 0:
    case 1:
      seq.configure(v, int(random() % 2) * 2 - 1, random() % 2, random() % 3,
                    random() % 2);
      break;
    case 2:
      seq.setExternal(random() % 2);
      break;
    case 3:
      seq.panic(v);
      for (int pitch : live)
        seq.lift(v, pitch);
      live.clear();
      break;
    case 4:
    case 5:
    case 6:
      seq.press(v, key, .8f);
      live.insert(key);
      break;
    case 7:
    case 8:
    case 9:
      seq.lift(v, key);
      live.erase(key);
      break;
    }
    seq.tick(v, 1000, frame % 51 == 0, frame % 1337 == 0);
    std::set<int> expected;
    if (!seq.active || seq.cvOnly ||
        (seq.slot >= 0 && seq.keyboard == A::independent))
      expected = live;
    if (!seq.cvOnly && seq.sounding >= 0)
      expected.insert(seq.sounding);
    assert(expected == v.held);
  }
  std::cout << "120000 frames of randomized live keys, mode changes, external "
               "edges, resets and panic PASS\n";
}
