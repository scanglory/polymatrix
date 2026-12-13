#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

// Pitch offsets are in semitones. Preserve the original MIDI number for
// key ownership, note releases, recording, and MIDI output.
struct TuningBank {
  using Scale = std::array<float, 128>;
  static constexpr int slots = 32;
  struct Table {
    std::array<std::atomic<float>, 128> value{};
    std::atomic<unsigned> generation{};
    // One bounded attempt from the audio thread. A concurrent import is
    // picked up at the next block. Never expose a half-written octave.
    bool read(Scale &out, unsigned &version) const {
      auto g = generation.load();
      if (g & 1)
        return false;
      for (int k = 0; k < 128; k++)
        out[k] = value[k].load();
      version = g;
      return g == generation.load();
    }
    bool publish(const Scale &in, unsigned g) {
      if ((g & 1) || !generation.compare_exchange_strong(g, g + 1))
        return false;
      for (int k = 0; k < 128; k++)
        value[k].store(in[k]);
      generation.store(g + 2);
      return true;
    }
  };
  std::array<Table, slots + 1> table;
  Table overlay;
  std::array<uint8_t, 16> msb{}, lsb{};
  int active = -1;
  unsigned seen = 0, seenOverlay = 0;
  void reset() {
    active = -1;
    msb.fill(127);
    lsb.fill(127);
  }
  TuningBank() { reset(); }
  int controller(int ch, int cc, int data) {
    if (cc == 101)
      msb[ch] = data;
    if (cc == 100)
      lsb[ch] = data;
    if (cc == 98 || cc == 99 || cc == 121)
      msb[ch] = lsb[ch] = 127;
    return cc == 6 && !msb[ch] && lsb[ch] == 3 && data <= slots ? data : -1;
  }
  // The selected table and the channel-wide scale/ octave correction are
  // independent. Repeated octave messages replace the previous offsets.
  template <class Voice>
  void sync(Voice &voice, int index, bool realtime = true) {
    if (index == active && seen == table[index].generation.load() &&
        seenOverlay == overlay.generation.load())
      return;
    Scale scale, extra;
    unsigned a, b;
    if (!table[index].read(scale, a) || !overlay.read(extra, b))
      return;
    for (int k = 0; k < 128; k++)
      scale[k] += extra[k];
    voice.tuning = scale;
    if (realtime || index != active)
      voice.soundingTuning = scale;
    active = index;
    seen = a;
    seenOverlay = b;
  }
  // Complete framed MTS message. An explicit file destination redirects
  // the dump (including files addressed to program 0) to a writable slot.
  bool parse(const uint8_t *p, int n, int channel, int destination = -1) {
    if (n < 8 || n > 520 || p[0] != 240 || p[n - 1] != 247 || p[3] != 8 ||
        (p[1] != 126 && p[1] != 127))
      return false;
    uint8_t sum = 0;
    for (int i = 1; i < n - 1; i++) {
      if (p[i] > 127)
        return false;
      sum ^= p[i];
    }
    int type = p[4];
    bool live = type == 8 || type == 9;
    bool bulk = type == 1 || type == 4;
    bool single = type == 2 || type == 7;
    bool banked = type >= 4 && type <= 7;
    if (!bulk && !single && !live && type != 5 && type != 6)
      return false;
    if (banked && (n < 9 || p[5] != 0))
      return false;
    if (!live && !single && (p[1] != 126 || (type != 1 && sum)))
      return false;
    int slot = destination >= 0 ? destination : live ? -1 : p[5 + banked];
    if (slot != -1 && (slot <= 0 || slot > slots))
      return false;
    auto &target = slot < 0 ? overlay : table[slot];
    Scale result;
    unsigned version;
    if (!target.read(result, version))
      return false;
    if (bulk || single) {
      int start = 6 + banked;
      int count = 128;
      if (single) {
        count = p[start++];
        if (!count || n != start + 4 * count + 1)
          return false;
      } else {
        start += 16;
        if (n != start + 384 + 2)
          return false;
      }
      for (int i = 0; i < count; i++) {
        int k = single ? p[start++] : i;
        int code = (p[start] << 14) | (p[start + 1] << 7) | p[start + 2];
        if (code != 0x1fffff)
          result[k] = float(code) / 16384 - k;
        start += 3;
      }
    } else {
      int width = (type == 6 || type == 9) ? 2 : 1;
      int start = live ? 8 : 23;
      if (n != start + 12 * width + (live ? 1 : 2))
        return false;
      if (live) {
        if (p[5] > 3)
          return false;
        int mask = (p[5] << 14) | (p[6] << 7) | p[7];
        if (!mask || (channel && !(mask & (1 << (channel - 1)))))
          return false;
      }
      for (int k = 0; k < 128; k++) {
        auto q = p + start + width * (k % 12);
        result[k] = width == 1 ? (int(q[0]) - 64) * .01f
                               : ((q[0] << 7) + q[1] - 8192) / 8192.f;
      }
    }
    return target.publish(result, version);
  }
};
