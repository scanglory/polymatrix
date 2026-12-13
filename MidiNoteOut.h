#pragma once
#include "MidiBridge.h"

// A key and a pattern can share a pitch. Retrigger with a balanced off/on
// pair, then keep the note alive until both sources have released it.
struct MidiNoteOut final : MidiBridge::NoteSink {
  juce::MidiBuffer events;
  int channel = 1, position = 0, budget = 0;
  bool restarting = true, keys = false, pattern = false;
  std::array<unsigned, 128> owners{};
  unsigned serial = 0;
  int count = 0;
  std::array<int, 4> chord{};

  void send(int note, int velocity) {
    const uint8_t data[] = {uint8_t((velocity ? 144 : 128) + channel - 1),
                            uint8_t(note), uint8_t(velocity)};
    events.addEvent(data, 3, position);
  }
  void change(int note, int velocity, unsigned source) {
    auto &mask = owners[note];
    if (!velocity) {
      if ((mask & source) && !(mask &= ~source))
        send(note, 0);
      return;
    }
    // Reserve room for all 128 possible outstanding offs. Each new
    // attack can add two events including its eventual release.
    if (budget == 0)
      return;
    --budget;
    if (mask)
      send(note, 0);
    mask |= source;
    send(note, velocity);
  }
  void key(int note, int velocity) override {
    if (keys)
      change(note, velocity, 1);
  }
  void clearKeys() override {
    if (keys)
      for (int n = 0; n < 128; ++n)
        change(n, 0, 1);
  }
  void stopPattern() {
    while (count)
      change(chord[--count], 0, 2);
  }
  bool wheels = false;
  int bend = 8192, modulation = 0;
  void wheel(bool pitch, int value) override {
    if (!wheels || !budget)
      return;
    --budget;
    if (pitch) {
      bend = value;
      events.addEvent(juce::MidiMessage::pitchWheel(channel, value), position);
    } else {
      modulation = value;
      events.addEvent(juce::MidiMessage::controllerEvent(channel, 1, value), position);
    }
  }
  void begin(int ch, bool k, bool p, bool w, bool inputChanged) {
    events.clear();
    position = 0;
    budget = 960; // JUCE caps VST3 at 2048 events including releases.
    // Return a downstream synth to neutral before dropping its route.
    if (restarting || channel != ch || !w || inputChanged) {
      if (bend != 8192) wheel(true, 8192);
      if (modulation) wheel(false, 0);
    }
    wheels = w;
    if (restarting || channel != ch || !k)
      clearKeys();
    if (restarting || channel != ch || !p)
      stopPattern();
    restarting = false;
    channel = ch;
    keys = k;
    pattern = p;
  }
  void program(int slot) {
    if (budget) {
      --budget;
      stopPattern();
      events.addEvent(juce::MidiMessage::programChange(channel, slot), position);
    }
  }
  void follow(const Arpeggiator &arp) {
    if (!pattern) return;
    const int next = arp.noteCount();
    if (serial != arp.attackSerial)
      stopPattern();
    else if (count == next) {
      int i = 0;
      while (i < next && chord[i] == arp.noteAt(i)) ++i;
      if (i == next) return;
    }
    serial = arp.attackSerial;
    std::array<int, 4> incoming{};
    for (int i = 0; i < next; ++i) {
      incoming[i] = arp.noteAt(i);
      if (std::find(chord.begin(), chord.begin() + count, incoming[i]) == chord.begin() + count)
        change(incoming[i], std::clamp(int(arp.lastVelocity * 127 + .5f), 1, 127), 2);
    }
    for (int i = 0; i < count; ++i)
      if (std::find(incoming.begin(), incoming.begin() + next, chord[i]) == incoming.begin() + next)
        change(chord[i], 0, 2);
    chord = incoming;
    count = next;
  }
};
