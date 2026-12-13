#pragma once
#include <array>
#include <atomic>
#include <cstdint>

// A step is published in one word. Four MIDI notes (one-based), ratchet
// count, legacy hold flag, velocity and incoming legato flag. Zero is a rest. Only the audio thread captures keys.
struct Sequence {
  static constexpr uint64_t tie = 1ULL << 40;
  static constexpr uint64_t legato = 1ULL << 48;
  static_assert(std::atomic<uint64_t>::is_always_lock_free);
  std::array<std::atomic<uint64_t>, 256> data{};
  std::atomic<int> length{0};
  bool append(uint64_t word) {
    int i = length.load();
    if (i >= 256)
      return false;
    data[i].store(word);
    length.store(i + 1);
    return true;
  }
};
struct SequenceBank {
  std::array<Sequence, 12> slots;
  std::atomic<int> tieNext{-1};
  std::atomic<int> recording{-1}, playhead{-1};
  std::atomic<int> repeats{1}, playingSlot{-1};
};
