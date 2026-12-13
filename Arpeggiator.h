#pragma once
#include "Sequence.h"
#include <algorithm>
#include <array>
#include <cstdint>

struct Arpeggiator {
  SequenceBank *bank = nullptr;
  int slot = -1;
  template <class Voice> void configure(Voice &v, int selected, bool run) {
    int record = bank ? bank->recording.load() : -1;
    if (selected != slot || record != armed) {
      release(v);
      restart();
      slot = selected;
      armed = record;
      chord = 0;
      captured = 0;
    }
    enable(v, run && armed < 0);
    if (bank && (!active || slot < 0 || !count))
      bank->playhead.store(-1);
  }
  int order = 0, octaves = 1, sounding = -1;
  double stepHz = 8, gate = .6, swing = .5;
  bool repeatEnds = true;
  bool active = false;
  float lastVelocity = 0, lastPitch = 0;
  int clockSamples = 0;
  bool external = false, resetHigh = false, waiting = true;
  double measured = 0;
  int elapsed = 0;
  bool clockGate() const { return clockSamples > 0; }
  bool keyGate() const { return count > 0; }
  void setExternal(bool use, bool changed = false) {
    if (external == use && !changed)
      return;
    external = use;
    measured = 0;
    elapsed = 0;
    restart();
  }
  template <class Voice> void release(Voice &v) {
    for (int i = 0; i < playingCount; ++i)
      v.off(playing[i]);
    playingCount = 0;
    sounding = -1;
  }
  template <class Voice> void enable(Voice &v, bool on) {
    if (active == on)
      return;
    if (on) {
      for (int i = 0; i < count; ++i)
        v.off(keys[i]);
      restart();
    } else {
      release(v);
      for (int i = 0; i < count; ++i)
        v.on(keys[i]);
    }
    active = on;
  }
  template <class Voice> void press(Voice &v, int key, float velocity) {
    if (key < 0 || key > 127)
      return;
    erase(key);
    if (!count)
      restart();
    if (armed >= 0 && bank && bank->recording.load() == armed && captured < 4) {
      bool duplicate = false;
      for (int j = 0; j < captured; j++)
        if (((chord >> (8 * j)) & 255) == uint64_t(key + 1))
          duplicate = true;
      if (!duplicate) {
        chord |= uint64_t(key + 1) << (8 * captured++);
        // A shared velocity CV follows the last key entered into the chord.
        chord = (chord & ~(uint64_t(127) << 41)) |
                (uint64_t(std::clamp(int(velocity * 127 + .5f), 1, 127)) << 41);
      }
    }
    keys[count++] = key;
    levels[key] = velocity;
    if (!active) {
      v.velocity = velocity;
      v.on(key);
    }
  }
  template <class Voice> void lift(Voice &v, int key) {
    erase(key);
    if (!count && armed >= 0 && captured && bank &&
        bank->recording.load() == armed) {
      auto &sequence = bank->slots[armed];
      sequence.append(chord | (uint64_t(bank->repeats.load()) << 32));
      if (sequence.length.load() == 256)
        bank->recording.store(-1);
      captured = 0;
      chord = 0;
    }
    if (!active)
      v.off(key);
    else if (!count)
      release(v);
  }
  template <class Voice>
  void tick(Voice &v, double rate, bool edge = false, bool reset = false,
            double hz = 0, bool divided = false) {
    if (clockSamples > 0)
      --clockSamples;
    if (external && !divided) {
      if (edge) {
        if (elapsed > 0 && elapsed < rate * 4)
          measured = rate / elapsed;
        elapsed = 1;
      } else if (elapsed > 0 && elapsed < rate * 5)
        ++elapsed;
    }
    bool force = reset && !resetHigh;
    resetHigh = reset;
    if (!active || !count)
      clockSamples = 0;
    if (!active || !count)
      return;
    if (force) {
      restart();
    }
    if (external && waiting && !edge && !force) {
      release(v);
      return;
    }
    if (external && (edge || force)) {
      waiting = false;
      phase = duration;
    }
    auto *sequence = slot >= 0 && bank ? &bank->slots[slot] : nullptr;
    int length = sequence ? sequence->length.load() : count * octaves;
    if (!length) {
      release(v);
      restart();
      return;
    }
    auto position = [&](uint32_t n) {
      if (order == 1 && !repeatEnds && length > 1) {
        int period = 2 * (length - 1);
        int step = int(n % period);
        return step < length ? step : period - step;
      }
      int pos = n % length;
      if (order == 1 && (n / length) % 2)
        pos = length - 1 - pos;
      if (order == 2) {
        uint32_t h = (n + 1) * 0x9e3779b9u;
        h = (h ^ (h >> 16)) * 0x7feb352du;
        pos = (h ^ (h >> 15)) % length;
      }
      return pos;
    };
    if (external ? (edge || force) : phase >= duration - 1.e-10) {
      if (reset)
        cursor = 0;
      clockSamples = std::max(1, int(rate * .002));
      phase = std::max(0., phase - duration);
      duration = external ? 1. : 2.0 * ((cursor & 1) ? 1 - swing : swing);
      int pos = position(cursor++);
      repeated = -1;
      tied = false;
      if (sequence) {
        bank->playhead.store(pos);
        word = sequence->data[pos].load();
        tied = sequence->data[position(cursor)].load() == Sequence::tie;
        transpose = keys[count - 1] - 60;
        int saved = int((word >> 41) & 127);
        level = saved ? saved / 127.f : levels[keys[count - 1]];
      } else {
        int key = keys[pos % count];
        word = uint64_t(key + 1);
        transpose = 12 * (pos / count);
        level = levels[key];
      }
      ratchets = std::clamp(int((word >> 32) & 255), 1, 8);
    }
    if (external && phase >= duration) {
      release(v);
      return;
    }
    double progress = phase / duration;
    int pulse = std::min(int(progress * ratchets), ratchets - 1);
    if (pulse != repeated) {
      repeated = pulse;
      if (word != Sequence::tie) {
        release(v);
        for (int j = 0; j < 4; j++) {
          int stored = int((word >> (8 * j)) & 255);
          if (!stored)
            break;
          int note = stored - 1 + transpose;
          if (note < 0 || note > 127)
            continue;
          playing[playingCount++] = sounding = note;
          lastPitch = std::clamp((note - 60) / 60.f, -1.f, 1.f);
          lastVelocity = level;
          v.velocity = level;
          v.on(note);
        }
      }
    }
    if (progress * ratchets - pulse >= gate && !(tied && pulse == ratchets - 1))
      release(v);
    phase += (external && !divided && measured > 0 ? measured
              : hz > 0                 ? hz
                                       : stepHz) /
             rate;
  }

private:
  std::array<int, 128> keys{};
  std::array<float, 128> levels{};
  int count = 0;
  std::uint32_t cursor = 0;
  std::array<int, 4> playing{};
  int playingCount = 0, armed = -1, captured = 0, ratchets = 1, repeated = -1,
      transpose = 0;
  uint64_t chord = 0, word = 0;
  bool tied = false;
  float level = 0;
  double phase = 1, duration = 1;
  void restart() {
    waiting = true;
    phase = duration = 1;
    cursor = 0;
  }
  void erase(int key) {
    for (int i = 0; i < count; i++)
      if (keys[i] == key) {
        for (int j = i + 1; j < count; j++)
          keys[j - 1] = keys[j];
        --count;
        break;
      }
  }
};
