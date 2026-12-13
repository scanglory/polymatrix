#include "Arpeggiator.h"
#include <cassert>
#include <cstdio>
#include <vector>

struct Trace {
  float velocity = 0;
  int voices = 1;
  int voiceLimit() const { return voices; }
  std::vector<int> events;
  void on(int n) { events.push_back(n); }
  void off(int n) { events.push_back(-n); }
};
int main() {
  SequenceBank bank;
  Arpeggiator a;
  Trace v;
  a.bank = &bank;
  auto &s = bank.slots[0];
  bank.recording = 0;
  a.configure(v, 0, false);
  a.press(v, 48, .5f);
  a.press(v, 60, 1);
  a.lift(v, 48);
  a.lift(v, 60);
  assert(s.length == 2 && uint32_t(s.data[0]) == 49 && uint32_t(s.data[1]) == 61);
  assert((s.data[1] & Sequence::legato) && !(s.data[0] & Sequence::legato));
  assert(((s.data[1] >> 41) & 127) == 127);
  s.append(s.data[1]);
  s.append(0);
  bank.recording = -1;
  a.configure(v, 0, true, Arpeggiator::independent);
  a.stepHz = 8;
  a.gate = .5;
  v.events.clear();
  for (int i = 0; i < 400; ++i) {
    a.tick(v, 800);
    assert(a.noteCount() == (i < 250));
    if (i < 250) assert(a.sounding == (i < 100 ? 48 : 60));
  }
  assert((v.events == std::vector<int>{48,60,-48,-60}));
  puts("Mono overlap, linked octave, held pitch and rest PASS");
  for (int voices : {2,4}) {
    v.voices = voices;
    bank.recording = 1;
    a.configure(v, 1, false);
    auto &c = bank.slots[1];
    c.length = 0;
    for (int pitch : {48,55}) {
      a.press(v, pitch, .9f);
      a.press(v, 60, .9f);
      a.lift(v, 60);
      a.lift(v, pitch);
      if (pitch == 48) bank.tieNext = 1;
    }
    assert(c.length == 2 && bank.tieNext == -1);
    c.append(Sequence::tie);
    c.append(0);
    bank.recording = -1;
    a.configure(v, 1, true, Arpeggiator::independent);
    v.events.clear();
    for (int i = 0; i < 400; ++i) {
      a.tick(v, 800);
      assert(a.noteCount() == (i < 250 ? 2 : 0));
    }
    assert((v.events == std::vector<int>{48,60,55,-48,-55,-60}));
  }
  puts("Duo and four voice shared tone, explicit tie, legacy hold PASS");
  a.setExternal(true);
  a.configure(v, 0, true, Arpeggiator::independent);
  v.events.clear();
  for (int i = 0; i < 220; ++i)
    a.tick(v, 800, i == 0 || i == 180);
  assert((v.events == std::vector<int>{48,60,-48}));
  a.panic(v);
  assert(a.noteCount() == 0 && v.events.back() == -60);
  v.voices = 1;
  bank.recording = 0;
  s.length = 255;
  a.configure(v, 0, false);
  a.press(v, 48, 1);
  a.press(v, 52, 1);
  a.lift(v, 48);
  a.lift(v, 52);
  assert(bank.recording == -1 && s.length == 256 && uint32_t(s.data[255]) == 49);
  puts("Late external edge, panic and mono recording at capacity PASS");
}
