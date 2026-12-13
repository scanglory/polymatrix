#include "Arpeggiator.h"
#include <cassert>
#include <iostream>
#include <set>
#include <vector>

struct Voice {
  std::set<int> keys;
  float velocity = 0;
  void on(int n) { assert(keys.insert(n).second); }
  void off(int n) { assert(keys.erase(n) == 1); }
};
using A = Arpeggiator;
int main() {
  SequenceBank bank;
  for (int k : {48, 55, 60})
    bank.slots[0].append(k + 1);
  bank.slots[1].append(73);
  bank.slots[2].append(75);
  for (bool external : {false, true}) {
    for (bool resume : {false, true}) {
      Voice v;
      A a;
      a.bank = &bank;
      a.stepHz = 10;
      a.resumeKeys = resume;
      a.configure(v, 0, true, A::firstNote);
      a.setExternal(external);
      a.press(v, 50, 1);
      a.tick(v, 1000, true);
      assert(a.sounding == 50);
      a.lift(v, 50);
      assert(v.keys.empty());
      a.press(v, 60, 1);
      a.tick(v, 1000);
      if (external) {
        assert(v.keys.empty());
        a.tick(v, 1000, true);
      }
      assert(a.sounding == (resume ? 67 : 60));
      a.lift(v, 60);
      a.panic(v);
      a.press(v, 55, 1);
      a.tick(v, 1000, true);
      assert(a.sounding == 55);
    }
    for (int order : {0, 1, 2})
      for (bool ends : {false, true}) {
        Voice v;
        A a;
        a.bank = &bank;
        a.order = order;
        a.repeatEnds = ends;
        a.stepHz = 10;
        a.queueChanges = true;
        a.configure(v, 0, true, A::independent);
        a.setExternal(external);
        int steps = order == 1 ? (ends ? 6 : 4) : 3;
        for (int n = 0; n <= 100 * steps; n++) {
          if (n == 17) a.configure(v, 1, true, A::independent);
          if (n == 25) a.configure(v, 0, true, A::independent);
          if (n == 26) assert(a.pending == -1);
          if (n >= 31 && n % 7 == 0)
            a.configure(v, 2, true, A::independent);
          a.tick(v, 1000, external && n % 100 == 0);
          assert(a.slot == (n == steps * 100 ? 2 : 0));
          assert(bank.playingSlot.load() == a.slot);
        }
        assert(a.sounding == 74);
        a.configure(v, 0, true, A::independent);
        a.configure(v, 0, false, A::independent);
        assert(v.keys.empty() && a.pending == -1 && a.slot == 0);
        a.configure(v, 0, true, A::independent);
        a.tick(v, 1000, true);
        a.configure(v, 1, true, A::independent);
        assert(a.pending == 1);
        a.panic(v);
        a.configure(v, 1, true, A::independent);
        a.tick(v, 1000, true);
        assert(a.suspended && v.keys.empty());
      }
    std::cout << (external ? "External" : "Internal")
              << " restart, resume, transpose, panic, cancel, replace and 3 cycle modes PASS\n";
  }
  for (int k : {48, 48, 55, 55, 48})
    bank.slots[3].append((k+1) | (uint64_t(10+bank.slots[3].length.load()) << 41));
  for (uint64_t chord : {49u | 56u<<8, 56u | 49u<<8, 128u})
    bank.slots[4].append(chord);
  for (int i=0;i<256;i++) bank.slots[5].append(49);
  for (int slot : {3,4,5}) {
    Voice v;
    A a;
    a.bank = &bank;
    a.order = 2;
    a.avoidRepeats = true;
    a.configure(v, slot, true, A::independent);
    a.setExternal(true);
    std::set<int> previous;
    for (int i=0;i<1000;++i) {
      a.tick(v,48000,true);
      assert(!v.keys.empty());
      if (slot==5) assert(a.sounding==48);
      else assert(previous != v.keys);
      previous=v.keys;
    }
  }
  std::cout << "Random duplicate pitches, reordered chords, MIDI 127 and 256 identical steps PASS\n";
}
