#pragma once
#include "Sequence.h"
#include <algorithm>
#include <array>
#include <cstdint>

struct Arpeggiator {
  SequenceBank *bank = nullptr;
  int slot = -1, pending = -1;
  bool resumeKeys = false, queueChanges = false, avoidRepeats = false;
  enum Keyboard { middleC, firstNote, independent };
  int keyboard = middleC;
  bool cvOnly = false, suspended = false;
  bool autonomous() const { return slot >= 0 && keyboard == independent; }
  bool direct() const { return !active || autonomous() || cvOnly; }
  bool running() const { return active && !suspended && (count || autonomous()); }
  bool contains(int key) const {
    return std::find(keys.begin(), keys.begin() + count, key) != keys.begin() + count;
  }
  template <class Voice>
  void configure(Voice &v, int selected, bool run, int mode = middleC,
                 bool disconnected = false) {
    int record = bank ? bank->recording.load() : -1;
    bool next = run && record < 0;
    if (selected < 0)
      mode = middleC;
    // Changing a requested slot is reversible until the next cycle.
    // A stop, recording or routing change always takes effect immediately.
    pending = -1;
    if (queueChanges && next && running() && selected >= 0 && slot >= 0 &&
        selected != slot && mode == keyboard && disconnected == cvOnly &&
        bank && cursor && bank->slots[slot].length.load() > 0) {
      pending = selected;
      return;
    }
    if (selected != slot || record != armed || mode != keyboard ||
        disconnected != cvOnly || next != active) {
      const bool wasDirect = direct();
      release(v);
      restart();
      if (record != armed || selected != slot) {
        chord = 0;
        captured = 0;
      }
      slot = selected;
      armed = record;
      keyboard = mode;
      cvOnly = disconnected;
      active = next;
      suspended = false;
      if (wasDirect != direct()) {
        for (int i = 0; i < count; ++i) {
          if (direct()) {
            v.velocity = levels[keys[i]];
            v.on(keys[i]);
          } else
            v.off(keys[i]);
        }
      }
    }
    if (bank && (!running() || slot < 0)) {
      bank->playhead.store(-1);
      bank->playingSlot.store(-1);
    }
  }
  int order = 0, octaves = 1, sounding = -1;
  double stepHz = 8, gate = .6, swing = .5;
  bool repeatEnds = true;
  bool active = false;
  unsigned attackSerial = 0;
  int noteCount() const { return playingCount; }
  int noteAt(int i) const { return playing[i]; }
  float lastVelocity = 0, lastPitch = 0;
  int clockSamples = 0;
  // The modulation clock continues without notes. The Step clock jack
  // retains its separate play gate and 2 ms pulse width.
  bool sampleEdge = false;
  int lightSamples = 0, sinceEdge = 0;
  bool external = false, resetHigh = false, waiting = true;
  // The internal grid advances through rests and gaps between key presses.
  bool lockGrid = false, rephased = false;
  double gridPhase = 1., gridDuration = 1.;
  bool gridOdd = false;
  double measured = 0;
  int elapsed = 0;
  bool clockGate() const { return clockSamples > 0; }
  bool keyGate() const { return count > 0; }
  // The pitch and velocity outputs hold the last key after gate release.
  float keyPitch = 0, keyVelocity = 0;
  void latchKey(int key) {
    keyPitch = std::clamp((key - 60) / 60.f, -1.f, 1.f);
    keyVelocity = levels[key];
  }
  bool patternPlaying() const {
    if (!running() || ((external || lockGrid) && waiting))
      return false;
    return slot < 0 || (bank && bank->slots[slot].length.load() > 0);
  }
  void setExternal(bool use, bool changed = false) {
    if (external == use && !changed)
      return;
    external = use;
    measured = 0;
    elapsed = 0;
    restart();
  }
  template <class Voice> void release(Voice &v) {
    // A live key and a step can own the same physical oscillator pitch.
    for (int i = 0; i < playingCount; ++i)
      if (!cvOnly && !(direct() && contains(playing[i])))
        v.off(playing[i]);
    playingCount = 0;
    sounding = -1;
  }
  template <class Voice> void panic(Voice &v) {
    release(v);
    if (active && autonomous())
      suspended = true;
    // Consume a queued selection before suspending. Otherwise the host's
    // next parameter block sees a new slot and starts it after panic.
    if (pending >= 0)
      slot = pending;
    clockSamples = 0;
    restart();
    pending = -1;
    if (bank) {
      bank->playhead.store(-1);
      bank->playingSlot.store(-1);
    }
  }
  template <class Voice> void enable(Voice &v, bool on) {
    if (on != active)
      configure(v, pending >= 0 ? pending : slot, on, keyboard, cvOnly);
  }
  template <class Voice> void press(Voice &v, int key, float velocity) {
    if (key < 0 || key > 127)
      return;
    erase(key);
    if (!count && !autonomous()) {
      if (resumeKeys && active && slot >= 0) {
        waiting = true;
        phase = duration = 1;
      } else
        restart();
    }
    int capacity = 4;
    if constexpr (requires { v.voiceLimit(); }) {
      capacity = std::clamp(v.voiceLimit(), 1, 4);
      if (count && captured && armed >= 0 && bank &&
          bank->recording.load() == armed && capacity == 1) {
        commitStep();
        chord = Sequence::legato;
      }
    }
    if (armed >= 0 && bank && bank->recording.load() == armed && captured < capacity) {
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
    latchKey(key);
    if (direct()) {
      v.velocity = velocity;
      v.on(key);
    }
  }
  template <class Voice> void lift(Voice &v, int key) {
    if (!contains(key))
      return;
    erase(key);
    if (count)
      latchKey(keys[count - 1]);
    if (!count && armed >= 0 && captured && bank &&
        bank->recording.load() == armed) {
      commitStep();
    }
    if (direct() && (cvOnly || std::find(playing.begin(), playing.begin() + playingCount,
                                         key) == playing.begin() + playingCount))
      v.off(key);
    if (active && !count && !autonomous()) {
      release(v);
      if (pending >= 0) {
        slot = pending;
        pending = -1;
        restart();
      }
    }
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
    rephased = false;
    bool gridEdge = false;
    const bool idle = !running() || (slot >= 0 && (!bank || !bank->slots[slot].length.load()));
    if (!external && (lockGrid || idle)) {
      if (force) {
        gridPhase = gridDuration = 1.;
        gridOdd = false;
      }
      gridEdge = gridPhase >= gridDuration - 1.e-10;
      if (gridEdge) {
        gridPhase = std::max(0., gridPhase - gridDuration);
        gridDuration = 2. * (gridOdd ? 1. - swing : swing);
        gridOdd = !gridOdd;
      }
      gridPhase += (hz > 0 ? hz : stepHz) / rate;
    } else {
      gridPhase = gridDuration = 1.;
      gridOdd = false;
    }
    // Use a single sample event, even for a pulse inside a previous gate.
    sampleEdge = external ? edge || force
               : lockGrid || idle ? gridEdge : force || phase >= duration - 1.e-10;
    if (sinceEdge < int(rate)) ++sinceEdge;
    if (lightSamples > 0) --lightSamples;
    if (sampleEdge) {
      // Bridge fast consecutive flashes but go dark on clock loss.
      lightSamples = int(rate * (sinceEdge < rate * .1 ? .11 : .05));
      sinceEdge = 0;
    }
    if (!running()) {
      clockSamples = 0;
      return;
    }
    if (force) {
      restart();
    }
    if (!external && lockGrid && waiting && !gridEdge) {
      release(v);
      return;
    }
    if (external && waiting && !edge && !force) {
      release(v);
      return;
    }
    if (external && (edge || force)) {
      waiting = false;
      phase = duration;
    }
    const bool advance = sampleEdge;
    if (pending >= 0 && bank && slot >= 0) {
      int length = bank->slots[slot].length.load();
      int period = order == 1 && length > 1
                       ? 2 * (length - (repeatEnds ? 0 : 1))
                       : length;
      if (!period || (advance && (reset || cursor % period == 0))) {
        release(v);
        slot = pending;
        pending = -1;
        cursor = 0;
        previousNotes = 0;
      }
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
    if (advance) {
      if (reset) {
        cursor = 0;
        previousNotes = 0;
      }
      clockSamples = std::max(1, int(rate * .002));
      phase = std::max(0., phase - duration);
      rephased = !external && (force || (waiting && !lockGrid));
      waiting = false;
      duration = external ? 1. : lockGrid ? gridDuration
                                          : 2.0 * ((cursor & 1) ? 1 - swing : swing);
      if (!external && lockGrid)
        phase = 0;
      int pos = position(cursor++);
      repeated = -1;
      tied = false;
      if (sequence) {
        word = sequence->data[pos].load();
        // Compare pitch sets, ignoring ratchet counts, velocity and key order.
        // Keep rests and ties intact. Scan at most one cycle for an alternative.
        if (order == 2 && avoidRepeats && previousNotes && uint32_t(word) &&
            sameNotes(previousNotes, uint32_t(word))) {
          for (int i = 1; i < length; ++i) {
            int other = (pos + i) % length;
            auto candidate = sequence->data[other].load();
            if (uint32_t(candidate) && !sameNotes(previousNotes, uint32_t(candidate))) {
              pos = other;
              word = candidate;
              break;
            }
          }
        }
        if (word != Sequence::tie)
          previousNotes = uint32_t(word);
        bank->playingSlot.store(slot);
        bank->playhead.store(pos);
        auto next = sequence->data[position(cursor)].load();
        tied = next == Sequence::tie || (next & Sequence::legato);
        transpose = 0;
        if (!autonomous()) {
          int root = 60;
          if (keyboard == firstNote) {
            for (int i = 0; i < length; ++i) {
              int stored = int(sequence->data[i].load() & 255);
              if (stored) {
                root = stored - 1;
                break;
              }
            }
          }
          transpose = keys[count - 1] - root;
        }
        int saved = int((word >> 41) & 127);
        level = saved ? saved / 127.f : autonomous() ? 1.f : levels[keys[count - 1]];
      } else {
        int key = keys[pos % count];
        word = uint64_t(key + 1);
        transpose = 12 * (pos / count);
        level = levels[key];
      }
      ratchets = std::clamp(int((word >> 32) & 255), 1, 8);
    }
    if ((external || lockGrid) && phase >= duration) {
      if (tied) return;
      release(v);
      return;
    }
    // Use the step clock's tolerance for subdivisions too. Repeated additions
    // can put an exact sample boundary just below the intended fraction.
    const double subdivisions = (phase + 1.e-10) * ratchets / duration;
    int pulse = std::min(int(subdivisions), ratchets - 1);
    if (pulse != repeated) {
      repeated = pulse;
      if (word != Sequence::tie) {
        const auto old = playing;
        const int keep = pulse == 0 && (word & Sequence::legato) ? playingCount : 0;
        if (!keep) {
          ++attackSerial;
          release(v);
        }
        playingCount = 0;
        sounding = -1;
        for (int j = 0; j < 4; j++) {
          int stored = int((word >> (8 * j)) & 255);
          if (!stored)
            break;
          int note = stored - 1 + transpose;
          if (note < 0 || note > 127)
            continue;
          playing[playingCount++] = sounding = note;
        }
        transition(old, keep, playing, playingCount, [&](int note) {
          lastPitch = std::clamp((note - 60) / 60.f, -1.f, 1.f);
          lastVelocity = level;
          if (!cvOnly && !(direct() && contains(note))) {
            v.velocity = level;
            v.on(note);
          }
        }, [&](int note) {
          if (!cvOnly && !(direct() && contains(note)))
            v.off(note);
        });
      }
    }
    if (subdivisions - pulse >= gate && !(tied && pulse == ratchets - 1))
      release(v);
    phase += (external && !divided && measured > 0 ? measured
              : hz > 0                 ? hz
                                       : stepHz) /
             rate;
    if (!external && !lockGrid) {
      // Continue the last interval if all keys are released mid-step.
      gridPhase = phase;
      gridDuration = duration;
      gridOdd = (cursor & 1) != 0;
    }
  }

  // Local and MIDI voices must see the same ordering. A common pitch
  // holds the gate open, so free the departing slots before an attack
  // could steal that pitch. Disjoint ties need overlap for legato glide.
  template <class Attack, class Lift>
  static void transition(const std::array<int, 4> &old, int before,
                         const std::array<int, 4> &next, int after,
                         Attack attack, Lift lift) {
    auto oldEnd = old.begin() + before;
    auto nextEnd = next.begin() + after;
    const bool shared = std::find_first_of(old.begin(), oldEnd, next.begin(), nextEnd) != oldEnd;
    auto depart = [&] {
      for (int i = 0; i < before; ++i)
        if (std::find(next.begin(), nextEnd, old[i]) == nextEnd)
          lift(old[i]);
    };
    if (shared)
      depart();
    for (int i = 0; i < after; ++i)
      if (std::find(old.begin(), oldEnd, next[i]) == oldEnd)
        attack(next[i]);
    if (!shared)
      depart();
  }

  bool rateLight() const noexcept { return lightSamples > 0; }
private:
  void commitStep() {
    auto &sequence = bank->slots[armed];
    int expected = armed;
    if (bank->tieNext.compare_exchange_strong(expected, -1))
      chord |= Sequence::legato;
    sequence.append(chord | (uint64_t(bank->repeats.load()) << 32));
    if (sequence.length.load() == 256) {
      expected = armed;
      bank->recording.compare_exchange_strong(expected, -1);
    }
    captured = 0;
    chord = 0;
  }
  std::array<int, 128> keys{};
  std::array<float, 128> levels{};
  int count = 0;
  static bool sameNotes(uint32_t a, uint32_t b) {
    if (a == b)
      return true;
    while (a) {
      uint32_t note = a & 255;
      int i = 0;
      while (i < 32 && ((b >> i) & 255) != note)
        i += 8;
      if (i == 32)
        return false;
      b &= ~(255u << i);
      a >>= 8;
    }
    return !b;
  }
  std::uint32_t cursor = 0, previousNotes = 0;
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
    previousNotes = 0;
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
