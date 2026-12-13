#include "Engine.h"
#ifdef TEST_MIDI_OUTPUT
#include "MidiNoteOut.h"
#endif
#include <iostream>
#include <stdexcept>

static void require(bool ok, const char *why) {
  if (!ok)
    throw std::runtime_error(why);
}

static void record(int voices) {
  Engine engine(48000);
  engine.setVoices(voices);
  SequenceBank bank;
  auto &arp = engine.arp;
  arp.bank = &bank;
  bank.recording = 0;
  arp.configure(engine, 0, false);
  for (int note = 48; note < 53; ++note)
    arp.press(engine, note, (note + 1) / 127.f);
  for (int note = 48; note < 53; ++note)
    arp.lift(engine, note);
  auto &seq = bank.slots[0];
  require(seq.length == 1, "extra recorded step");
  const uint64_t word = seq.data[0];
  for (int i = 0; i < 4; ++i)
    require(int((word >> (8*i)) & 255) == (i < voices ? 49+i : 0),
            "step exceeds voice mode");
  require(int((word >> 41) & 127) == 48+voices, "ignored key changed step velocity");
}

static void tied(int voices, int policy, int replaced) {
  Engine e(48000);
  e.setVoices(voices);
  e.setAllocation(policy);
  SequenceBank bank;
  auto &a = e.arp;
  a.bank = &bank;
  uint64_t start = 0, finish = 0;
  for (int i = 0; i < voices; ++i) {
    start |= uint64_t(49 + i) << (8*i);
    finish |= uint64_t(i == replaced ? 73 : 49+i) << (8*i);
  }
  bank.slots[0].append(start);
  bank.slots[0].append(finish | Sequence::legato);
  a.configure(e, 0, true, Arpeggiator::independent);
  a.setExternal(true);
  a.tick(e, 48000, true);
  const auto serial = a.attackSerial;
  a.tick(e, 48000, true);
  require(a.attackSerial == serial, "unexpected legato attack");
  for (int i = 0; i < voices; ++i) {
    const int expected = i == replaced ? 72 : 48+i;
    int found = 0;
    for (int j = 0; j < 4; ++j)
      if (e.voiceActive(j) && e.assignedPitches()[j] == expected)
        ++found;
    require(found == 4/voices, "tied chord lost an oscillator");
  }
}

static void ratchets(int rate, int clock, int repeats) {
  SequenceBank bank;
  bank.slots[0].append(49 | (uint64_t(repeats) << 32));
  Engine e(rate);
  auto &a = e.arp;
  a.bank = &bank;
  a.stepHz = 10;
  a.gate = .5;
  a.lockGrid = clock == 1;
  a.setExternal(clock == 2);
  a.configure(e, 0, true, Arpeggiator::independent);
  const int period = rate / 10;
  for (int i = 0; i < 4*period; ++i) {
    a.tick(e, rate, i % period == 0);
    // Integer reference for both exact and fractional sample boundaries.
    int subdivision = 2*i*repeats / period;
    require(a.sounding == (subdivision % 2 ? -1 : 48), "ratchet gate timing");
    require(int(a.attackSerial) == 1 + subdivision/2, "ratchet attack timing");
  }
}

#ifdef TEST_MIDI_OUTPUT
static void midiOrder() {
  SequenceBank bank;
  bank.slots[0].append(49 | (61 << 8));
  bank.slots[0].append(49 | (63 << 8) | Sequence::legato);
  Engine e(48000);
  auto &a = e.arp;
  a.bank = &bank;
  a.configure(e, 0, true, Arpeggiator::independent);
  a.setExternal(true);
  MidiNoteOut out;
  out.begin(1, false, true, false, false);
  for (int i = 0; i < 2; ++i) {
    out.position = i*100;
    a.tick(e, 48000, true);
    out.follow(a);
  }
  std::array<int, 4> expected{48, 60, -60, 62};
  int i = 0;
  for (auto event : out.events) {
    auto m = event.getMessage();
    require(i < 4 && event.samplePosition == i/2*100 &&
                expected[i] == (m.isNoteOn() ? 1 : -1)*m.getNoteNumber(),
            "MIDI common tone order");
    ++i;
  }
  require(i == 4, "MIDI event count");
}
#endif

int main() {
  for (int voices : {2, 4}) {
    record(voices);
    for (int policy = 0; policy <= 10; ++policy)
      for (int i = 0; i < voices; ++i)
        tied(voices, policy, i);
  }
  std::cout << "Recording limits and 66 tied chord changes PASS\n";
  for (int rate : {44100, 48000, 96000})
    for (int clock : {0, 1, 2})
      for (int repeats = 1; repeats <= 8; ++repeats)
        ratchets(rate, clock, repeats);
  std::cout << "72 clock, sample rate and ratchet combinations PASS\n";
#ifdef TEST_MIDI_OUTPUT
  midiOrder();
  std::cout << "MIDI output ordering PASS\n";
#endif
}
