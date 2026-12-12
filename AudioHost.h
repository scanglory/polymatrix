#pragma once
#include "MidiBridge.h"
#include "Preset.h"
struct Preview final : juce::AudioIODeviceCallback {
  std::unique_ptr<Engine> synth;
  std::atomic<int> peak{0};
  int rate = 0;
  uint64_t frame = 0;
  MidiBridge midi;
  static_assert(std::atomic<float>::is_always_lock_free);
  std::array<std::atomic<float>, 72> pending{}, visibleDepth{};
  Preview() {
    for (auto &v : pending)
      v.store(2);
  }
  void syncRoutes() noexcept {
    if (!synth)
      return;
    for (int i = 0; i < 72; ++i) {
      auto &d = synth->matrix.depth[i / 12][i % 12];
      if (pending[i].load() != 2) {
        auto v = pending[i].exchange(2);
        if (v != 2)
          d = v;
      }
      if (visibleDepth[i].load() != d)
        visibleDepth[i].store(d);
    }
  }
  Matrix initial;
  std::string preset;
  int voices = 0;
  bool patchOverride = false;
  int route = 2;
  bool live = false, narrow = false;
  std::atomic<int> quietFrames{0};
  std::atomic<int> active{0};
  static_assert(std::atomic<int>::is_always_lock_free);
  void audioDeviceAboutToStart(juce::AudioIODevice *device) override {
    rate = int(device->getCurrentSampleRate());
    frame = 0;
    if (!preset.empty()) {
      std::istringstream input(preset);
      synth = readPreset(input, rate);
      if (!synth)
        return;
      if (patchOverride)
        synth->matrix = initial;
      if (voices)
        synth->setVoices(voices);
      return;
    }
    synth = std::make_unique<Engine>(rate, narrow ? 0.155f : 0.25f);
    if (narrow)
      synth->wave = 4;
    synth->amp.curved = synth->contour.curved = true;
    synth->matrix = initial;
    synth->route = route;
    synth->candidate = 1;
    synth->factor = 4;
    if (voices)
      synth->setVoices(voices);
  }
  void audioDeviceStopped() override {}
  void audioDeviceIOCallbackWithContext(
      const float *const *, int, float *const *out, int channels, int frames,
      const juce::AudioIODeviceCallbackContext &) override {
    int audible = 0;
    float maximum = 0;
    if (live) {
      midi.drain(*synth);
      syncRoutes();
    }
    for (int i = 0; i < frames; ++i, ++frame) {
      if (!live && frame == 0)
        synth->on(45);
      if (!live && frame == rate / 2)
        synth->on(52);
      if (!live && frame == rate) {
        synth->off(45);
        synth->off(52);
      }
      auto s = synth->tick();
      maximum = std::max({maximum, std::abs(s[0]), std::abs(s[1])});
      audible += std::abs(s[0]) > 0.0001f;
      for (int j = 0; j < channels; ++j)
        if (out[j])
          out[j][i] = 0.12f * s[j % 2];
    }
    peak.store(int(maximum * 1200), std::memory_order_relaxed);
    if (active.load() < 1000000000)
      active.fetch_add(audible);
    if (audible)
      quietFrames.store(0);
    else if (quietFrames.load() < 1000000000)
      quietFrames.fetch_add(frames);
  }
};
