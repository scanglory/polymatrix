#include "Engine.h"
#include <iostream>
#include <juce_audio_devices/juce_audio_devices.h>
int render();
struct Preview final : juce::AudioIODeviceCallback {
  std::unique_ptr<Engine> synth;
  int rate = 0, frame = 0;
  std::atomic<int> active{0};
  static_assert(std::atomic<int>::is_always_lock_free);
  void audioDeviceAboutToStart(juce::AudioIODevice *device) override {
    rate = int(device->getCurrentSampleRate());
    frame = 0;
    synth = std::make_unique<Engine>(rate);
    synth->candidate = 1;
    synth->factor = 4;
  }
  void audioDeviceStopped() override {}
  void audioDeviceIOCallbackWithContext(
      const float *const *, int, float *const *out, int channels, int frames,
      const juce::AudioIODeviceCallbackContext &) override {
    int audible = 0;
    for (int i = 0; i < frames; ++i, ++frame) {
      if (frame == 0)
        synth->on(45);
      if (frame == rate / 2)
        synth->on(52);
      if (frame == rate) {
        synth->off(45);
        synth->off(52);
      }
      auto s = synth->tick();
      audible += std::abs(s[0]) > 0.0001f;
      for (int j = 0; j < channels; ++j)
        if (out[j])
          out[j][i] = 0.12f * s[j % 2];
    }
    active.fetch_add(audible, std::memory_order_relaxed);
  }
};
int main(int argc, char **argv) {
  std::string mode = argc > 1 ? argv[1] : "";
  if (mode == "--render")
    return render();
  if (mode != "--preview") {
    std::cout << "SoundLab --render (write evidence) | --preview (two-note "
                 "output test)\n";
    return 0;
  }
  juce::ScopedJuceInitialiser_GUI init;
  Preview preview;
  juce::AudioDeviceManager devices;
  auto error = devices.initialiseWithDefaultDevices(0, 2);
  if (error.isNotEmpty()) {
    std::cerr << error << '\n';
    return 1;
  }
  devices.addAudioCallback(&preview);
  juce::Thread::sleep(2200);
  devices.removeAudioCallback(&preview);
  std::cout << preview.rate << " Hz, non-silent callback frames "
            << preview.active.load() << '\n';
  return preview.active > 1000 ? 0 : 1;
}
