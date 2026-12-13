#include "Engine.h"
#include "Tuning.h"
#include <cassert>
#include <iostream>
#include <memory>
#include <vector>
using Bytes = std::vector<uint8_t>;
static Bytes dump(int type, int index) {
  Bytes b = {240, 126, 127, 8, uint8_t(type)};
  if (type != 1)
    b.push_back(0);
  b.push_back(index);
  b.insert(b.end(), 16, 32);
  if (type == 1 || type == 4) {
    for (int i = 0; i < 128; i++)
      b.insert(b.end(), {uint8_t(i), 32, 0});
  } else
    for (int i = 0; i < 12; i++) {
      b.push_back(64 + i);
      if (type == 6)
        b.push_back(0);
    }
  uint8_t sum = 0;
  for (size_t i = 1; i < b.size(); ++i)
    sum ^= b[i];
  b.insert(b.end(), {sum, 247});
  return b;
}
int main() {
  TuningBank bank;
  auto v = std::make_unique<Engine>(48000);
  auto load = [&](const Bytes &msg, int ch = 0, int dest = -1) {
    return bank.parse(msg.data(), int(msg.size()), ch, dest);
  };
  for (int i = 1; i <= 32; i++) {
    auto b = dump(i % 2 ? 1 : 4, i);
    for (int n = 0; n < int(b.size()); ++n)
      assert(!bank.parse(b.data(), n, 0));
    assert(load(b));
    bank.sync(*v, i);
    for (float x : v->tuning)
      assert(x == .25f);
  }
  assert(!load(dump(1, 0)) && !load(dump(1, 33)));
  assert(load(dump(1, 0), 0, 2));
  bank.sync(*v, 0);
  for (float x : v->tuning)
    assert(x == 0);
  for (int t : {5, 6}) {
    auto b = dump(t, 5);
    assert(load(b));
    b[24] ^= 1;
    assert(!load(b));
    bank.sync(*v, 5);
    for (int i = 0; i < 128; i++)
      assert(std::abs(v->tuning[i] - i % 12 * (t == 5 ? .01 : 1. / 64)) <
             1.e-6);
  }
  Bytes live{240, 127, 127, 8, 8, 2, 0, 0};
  live.insert(live.end(), 12, 90);
  live.push_back(247);
  assert(!load(live, 15) && load(live, 16));
  bank.sync(*v, 1);
  assert(std::abs(v->tuning[60] - .51f) < 1.e-6);
  live[4] = 9;
  live.resize(8);
  for (int k = 0; k < 12; k++)
    live.insert(live.end(), {32, 0});
  live.push_back(247);
  assert(load(live, 16));
  bank.sync(*v, 1);
  assert(v->tuning[60] == -.25f);
  live[5] = 4;
  assert(!load(live));
  bank.overlay.publish({}, bank.overlay.generation.load());
  bank.sync(*v, 1);
  v->setVoices(4);
  for (int n : {60, 64, 67, 71})
    v->on(n);
  v->tick();
  for (int i = 0; i < 4; i++)
    assert(v->currentPitch(i) == v->assignedPitches()[i] + .25f);
  assert(
      load({240, 127, 127, 8, 2, 1, 2, 60, 61, 64, 0, 64, 127, 127, 127, 247}));
  bank.sync(*v, 1);
  v->tick();
  assert(v->soundingTuning[60] == 1.5f && v->soundingTuning[64] == .25f);
  assert(load({240, 126, 127, 8, 7, 0, 1, 1, 60, 59, 64, 0, 247}));
  bank.sync(*v, 1, false);
  assert(v->soundingTuning[60] == 1.5f && v->tuning[60] == -.5f);
  v->off(60);
  v->on(60);
  assert(v->soundingTuning[60] == -.5f);
  assert(!load({240, 127, 127, 8, 2, 1, 1, 60, 61, 255, 0, 247}));
  assert(!load({240, 127, 127, 8, 2, 1, 2, 60, 61, 64, 0, 247}));
  bank.controller(2, 101, 0);
  bank.controller(2, 100, 3);
  assert(bank.controller(1, 6, 1) == -1 && bank.controller(2, 6, 32) == 32);
  bank.controller(2, 99, 0);
  assert(bank.controller(2, 6, 1) == -1);
  auto g = std::make_unique<Engine>(48000);
  g->setVoices(1);
  g->tuning[72] = .5f;
  g->on(60);
  g->glideMs = 100;
  g->on(72);
  for (int i = 0; i < 2400; i++)
    g->tick();
  assert(std::abs(g->currentPitch(0) - 66.25f) < .02f);
  for (int i = 0; i < 2500; i++)
    g->tick();
  assert(g->currentPitch(0) == 72.5f);
  std::cout
      << "32 slots, protected 0, bulk 1/4, notes 2/7, octave 5/6/8/9, masks, "
         "checksums, truncation, RPN, four voices and glide PASS\n";
}
