#pragma once
#include "Engine.h"
#include <juce_audio_devices/juce_audio_devices.h>

// Producers never wait. If delivery fails, discard pending events and release
// every note on the next audio block rather than risking a stuck gate.
struct MidiBridge final : juce::MidiInputCallback {
  // These are software response laws. Apply once, before CV, capture and
  // MIDI fan-out. Stored steps already contain their performance velocity.
  enum Curve { linear, baseCurve, hard, soft };
  int curve = linear;
  static int response(int value, int mode) noexcept {
    if (!value || mode == linear)
      return value;
    const double x = value / 127.;
    const double y = mode == hard ? x*x : mode == soft ? x*(2-x)
                                               : x + (x-.5)*x*(1-x);
    return std::clamp(int(127*y+.5), 1, 127);
  }
  struct NoteSink {
    virtual void key(int, int) = 0;
    virtual void wheel(bool pitch, int value) = 0;
    virtual void clearKeys() = 0;
    virtual ~NoteSink() = default;
  };
  NoteSink *sink = nullptr;
  struct Event {
    int status, key, value;
  };
  std::array<Event, 256> ring{};
  std::atomic<unsigned> head{}, tail{}, drops{}, processed{};
  std::atomic_flag writing = ATOMIC_FLAG_INIT;
  static_assert(std::atomic<unsigned>::is_always_lock_free);
  unsigned recovered = 0, source = 0, destination = 0;

  void handleIncomingMidiMessage(juce::MidiInput *,
                                 const juce::MidiMessage &m) override {
    if (m.getRawDataSize() != 3 && !m.isChannelPressure())
      return;
    auto data = m.getRawData();
    int status = data[0] & 240;
    if (status != 128 && status != 144 && status != 176 && status != 224 &&
        status != 208)
      return;
    if (writing.test_and_set()) {
      ++drops;
      return;
    }
    unsigned h = head.load();
    if (h - tail.load() >= ring.size())
      ++drops;
    else {
      ring[h % ring.size()] = {data[0], data[1], status == 208 ? 0 : data[2]};
      head.store(h + 1);
    }
    writing.clear();
  }
  // The arp has one entry per pitch. Multiple MIDI events can own that
  // entry, including overlapping notes from the same piano-roll lane.
  std::array<std::array<uint16_t, 128>, 16> depth{};
  std::array<uint16_t, 128> pressed{}, sustained{};
  uint16_t pedals = 0;
  bool hold = false;
  // In Omni mode each shared controller follows its most recent sender.
  int bendOwner=-1, wheelOwner=-1, pressureOwner=-1, expressionOwner=-1;
  void resetControllers(Engine &engine, int channel) noexcept {
    pedals &= ~(1u << channel);
    if (!hold)
      clearSustained(engine);
    if (bendOwner == channel) {
      if (sink && engine.bendCents != 0) sink->wheel(true,8192);
      engine.bendCents = 0;
      bendOwner = -1;
    }
    if (wheelOwner == channel) {
      if (sink && engine.mod.wheel != 0) sink->wheel(false,0);
      engine.mod.wheel = 0;
      wheelOwner = -1;
    }
    if (pressureOwner == channel) {
      engine.pressure = 0;
      pressureOwner = -1;
    }
    if (expressionOwner == channel) {
      engine.expressionPedal = 0;
      expressionOwner = -1;
    }
  }
  void clearSustained(Engine &engine) noexcept {
    for (int i = 0; i < 128; i++) {
      if (!sustained[i])
        continue;
      sustained[i] &= pedals;
      if (!sustained[i] && !pressed[i])
        engine.arp.lift(engine, i);
    }
  }
  void setHold(Engine &engine, bool enabled, bool changing = false) noexcept {
    if (hold && (changing || !enabled))
      clearSustained(engine);
    hold = enabled;
  }
  void release(Engine &engine) noexcept {
    engine.arp.panic(engine);
    releaseKeys(engine);
  }
  void releaseKeys(Engine &engine) noexcept {
    if (sink) sink->clearKeys();
    depth = {};
    pressed = {};
    sustained = {};
    pedals = 0;
    engine.expressionPedal = engine.pressure = engine.velocity = 0;
    for (int n = 0; n < 128; n++)
      engine.arp.lift(engine, n);
    engine.arp.keyVelocity = engine.arp.keyPitch = 0;
  }
  void drain(Engine &engine) noexcept {
    unsigned t = tail.load(), end = head.load(), lost = drops.load();
    if (lost != recovered) {
      recovered = lost;
      tail.store(end);
      release(engine);
      return;
    }
    while (t != end) {
      auto [raw, key, value] = ring[t++ % ring.size()];
      const int status = raw & 240, channel = raw & 15;
      const uint16_t bit = 1u << channel;
      if (key > 127 || value > 127)
        continue;
      if (status == 144 && value) {
        if (hold && engine.arp.active && !pedals &&
            std::none_of(pressed.begin(), pressed.end(),
                         [](uint16_t mask) { return mask != 0; }))
          clearSustained(engine);
        if (depth[channel][key] == UINT16_MAX) {
          release(engine);
          continue;
        }
        value = response(value, curve);
        if (sink) sink->key(key, value);
        ++depth[channel][key];
        pressed[key] |= bit;
        sustained[key] &= ~bit;
        engine.arp.press(engine, key, value / 127.f);
      } else if (status == 128 || status == 144) {
        if (depth[channel][key] && --depth[channel][key] == 0) {
          pressed[key] &= ~bit;
          if (sink && !pressed[key]) sink->key(key, 0);
          if ((pedals & bit) || hold)
            sustained[key] |= bit;
          if (!pressed[key] && !sustained[key])
            engine.arp.lift(engine, key);
        }
      } else if (status == 176 && key == 64) {
        if (value >= 64)
          pedals |= bit;
        else {
          pedals &= ~bit;
          if (!hold)
            clearSustained(engine);
        }
      } else if (status == 176 && key == 121) {
        resetControllers(engine,channel);
      } else if (status == 176 && key == 80) {
        engine.setVoices(value < 43 ? 1 : value < 85 ? 2 : 4);
      } else if (status == 176 && key == 81) {
        engine.wave = std::min(4, value * 5 / 128);
      } else if (status == 208) {
        pressureOwner = channel;
        engine.pressure = key / 127.f;
      } else if (status == 224) {
        bendOwner = channel;
        const int pitch = (value << 7) + key;
        engine.bendCents = (pitch - 8192) * 200.f / 8192;
        if (sink) sink->wheel(true, pitch);
      } else if (key == 120 || key == 123)
        release(engine);
      else if (key == 102)
        source = value;
      else if (key == 103)
        destination = value;
      else if (key == 104)
        engine.matrix.set(source, destination,
                          (value - 64) / (value < 64 ? 64.f : 63.f));
      else if (key == 105 && value == 127)
        engine.matrix.depth = {};
      else if (key == 11) {
        expressionOwner = channel;
        engine.expressionPedal = value / 127.f;
      } else if (key == 1) {
        wheelOwner = channel;
        engine.mod.wheel = value / 127.f;
        if (sink) sink->wheel(false, value);
      } else if (key == 25)
        engine.mod.rateHz = .07f * std::pow(20.f / .07f, value / 127.f);
      else if (key == 26)
        engine.mod.pitchCents = 200.f * value / 127;
      else if (key == 27)
        engine.mod.filterOctaves = 4.f * value / 127;
      else if (key == 28)
        engine.mod.pwm = .09f * value / 127;
      else if (key == 29)
        engine.mod.group = value < 43 ? 0 : value < 85 ? 1 : 2;
      else if (key == 30)
        engine.mod.auxHz = .07f * std::pow(20.f / .07f, value / 127.f);
      else if (key == 31)
        engine.mod.auxOctaves = 4.f * value / 127;
      else if (key == 74)
        engine.cutoff = 40 * std::exp2(value * 8.5f / 127);
      else if (key == 71)
        engine.res = value / 127.f;
      else if (key == 16)
        engine.spacing = (value - 64) * 3.f / (value < 64 ? 64 : 63);
      else if (key == 17)
        engine.res2 = value == 0 ? -1.f : (value - 1) / 126.f;
      else if (key == 18)
        engine.tracking = value / 127.f;
      else if (key == 19)
        engine.timeMs = 35 + 745.f * value / 127;
      else if (key == 20)
        engine.spacingMs = (value - 64) * 5.f;
      else if (key == 21)
        engine.feedback = .92f * value / 127;
      else if (key == 22)
        engine.pingPong = value >= 64;
      else if (key == 23)
        engine.multiTrigger = value >= 64;
      else if (key == 73)
        engine.amp.attack = .002f * std::pow(5000.f, value / 127.f);
      else if (key == 72)
        engine.amp.release = .002f * std::pow(5000.f, value / 127.f);
      else if (key == 24)
        engine.envAmount = (value - 64) / 16.f;
      else if (key == 91)
        engine.delay = value / 127.f;
      ++processed;
    }
    tail.store(t);
  }
};
