#pragma once
// Included in the instrument namespace. The positions are the panel's
// normalized host values, so skewed dials follow their visible travel.
struct PanelCC {
  static constexpr int knobs[] = {3, 5, 8, 9, 12, 13, 14, 15, 16, 17, 18};
  static constexpr const char *names[] = {
      "mainHz", "glide",   "arpRate",  "noiseHP",  "timeMs",  "offsetMs",
      "swing",  "arpGate", "osc2Tune", "osc3Tune", "osc4Tune"};
  static constexpr int count = std::size(knobs);
  struct Pair {
    int coarse = -1, fine = -1;
  };
  std::array<std::array<Pair, count>, 16> parts{};
  std::array<int, 128> last{};
  std::array<RangedAudioParameter *, count> params{};
  std::array<int, 64> index{};
  int input = 0, inputChannel = 0, mode = 0, channel = 0;
  unsigned generation = 0;
  std::atomic<float> *transmit, *receive;
  explicit PanelCC(State &s) {
    transmit = s.getRawParameterValue("sendPanel");
    receive = s.getRawParameterValue("readPanel");
    index.fill(-1);
    for (int i = 0; i < count; i++) {
      params[i] = s.getParameter(names[i]);
      jassert(params[i] != nullptr);
      index[knobs[i]] = index[knobs[i] + 32] = i;
    }
  }
  void reset() { mode = input = 0; }
  // Commit the final position once per host block, before reading the
  // engine parameters. Keep the two halves isolated by MIDI channel.
  unsigned ingest(const MidiBuffer &events, int listen, unsigned version) {
    const int read = int(receive->load());
    if (!read) {
      input = 0;
      return 0;
    }
    if (input != read || inputChannel != listen || generation != version) {
      parts = {};
      input = read;
      inputChannel = listen;
    }
    unsigned changed = 0;
    std::array<float, count> positions{};
    for (auto event : events) {
      auto *d = event.data;
      if (event.numBytes != 3 || (d[0] & 240) != 176 || d[1] >= 64 ||
          d[2] > 127)
        continue;
      const int ch = d[0] & 15, i = index[d[1]];
      if (i < 0 || (listen && ch + 1 != listen))
        continue;
      bool fine = d[1] >= 32;
      if (read == 1) {
        if (fine)
          continue;
        positions[i] = d[2] / 127.f;
      } else {
        auto &p = parts[ch][i];
        (fine ? p.fine : p.coarse) = d[2];
        if (p.coarse < 0 || p.fine < 0)
          continue;
        positions[i] = ((p.coarse << 7) | p.fine) / 16383.f;
      }
      changed |= 1u << i;
    }
    for (int i = 0; i < count; i++)
      if ((changed & (1u << i)) && params[i]->getValue() != positions[i])
        params[i]->setValueNotifyingHost(positions[i]);
    return changed;
  }
  // A raw program may arrive after the block's controls have been read.
  // Remember its mode and bank without echoing them on the next block.
  void acceptProgram(int selected) {
    if (selected > 0) {
      last[91] = 64;
      last[93] = threeWay((selected - 1) / 4);
    }
  }
  static int threeWay(int i) { return i == 0 ? 0 : i == 1 ? 64 : 127; }
  template <class Processor>
  void send(Processor &s, unsigned changed, bool incomingProgram) {
    auto &out = s.output;
    int next = int(transmit->load());
    unsigned version = s.stateGeneration.load();
    bool armed =
        next && mode == next && channel == out.channel && generation == version;
    generation = version;
    mode = next;
    channel = out.channel;
    if (!mode)
      return;
    auto write = [&](int cc, int value) {
      if (out.budget) {
        --out.budget;
        out.events.addEvent(MidiMessage::controllerEvent(channel, cc, value),
                            0);
      }
    };
    auto update = [&](int cc, int value, bool echo = false) {
      if (armed && !echo && value >= 0 && value != last[cc]) {
        if (cc < 32 && mode == 2) {
          write(cc, value >> 7);
          write(cc + 32, value & 127);
        } else
          write(cc, value);
      }
      last[cc] = value;
    };
    for (int i = 0; i < count; i++) {
      float v = std::clamp(params[i]->getValue(), 0.f, 1.f);
      update(knobs[i], int(std::round(v * (mode == 2 ? 16383 : 127))),
             changed & (1u << i));
    }
    auto binary = [](bool on) { return on ? 127 : 0; };

    update(65, binary(s.dial[3]->load() > 0), changed & 2);
    update(69, binary(s.ar[6]->load() > .5f));
    update(73, binary(s.ar[3]->load() > .5f));
    for (int i = 0; i < 4; i++) {
      int range = int(s.bank[i][1]->load());
      // 32' is a software extension without a matching controller value.
      update(74 + i, range ? 32 * range - 16 : -1);
      update(80 + i, binary(s.syncParams[i]->load() > .5f));
    }
    int curve = int(s.curve->load());
    update(85, curve == 0 ? 64 : curve == 1 ? 0 : 127);
    update(86, binary(s.gated->load() > .5f));
    update(87, binary(s.legato->load() > .5f));
    update(88, binary(s.engine->pingPong));
    update(89, binary(s.mode[4]->load() > 0));
    const int selected = int(s.pattern->load());
    update(90, binary(s.positiveSquare->load() < .5f));
    update(91,
           s.sequences.recording.load() >= 0 ? 127
           : selected                        ? 64
                                             : 0,
           incomingProgram);
    update(92, threeWay(int(s.ar[0]->load())));
    update(93, threeWay(selected ? (selected - 1) / 4 : int(s.ar[1]->load())),
           incomingProgram);
    update(94, threeWay(int(s.p[9]->load())));
    update(95, binary(s.mode[3]->load() > .5f));
  }
};
