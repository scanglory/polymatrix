#include "MidiBridge.h"
#include "PatchFile.h"
#include <iostream>
#include <juce_audio_devices/juce_audio_devices.h>
int render();
struct Preview final : juce::AudioIODeviceCallback {
  std::unique_ptr<Engine> synth;
  int rate = 0;
  uint64_t frame = 0;
  MidiBridge midi;
  Matrix initial;
  int route = 2;
  bool live = false, narrow = false;
  std::atomic<int> quietFrames{0};
  std::atomic<int> active{0};
  static_assert(std::atomic<int>::is_always_lock_free);
  void audioDeviceAboutToStart(juce::AudioIODevice *device) override {
    rate = int(device->getCurrentSampleRate());
    frame = 0;
    synth = std::make_unique<Engine>(rate, narrow ? 0.155f : 0.25f);
    if (narrow)
      synth->wave = 4;
    synth->amp.curved = synth->contour.curved = true;
    synth->matrix = initial;
    synth->route = route;
    synth->candidate = 1;
    synth->factor = 4;
  }
  void audioDeviceStopped() override {}
  void audioDeviceIOCallbackWithContext(
      const float *const *, int, float *const *out, int channels, int frames,
      const juce::AudioIODeviceCallbackContext &) override {
    int audible = 0;
    if (live)
      midi.drain(*synth);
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
      audible += std::abs(s[0]) > 0.0001f;
      for (int j = 0; j < channels; ++j)
        if (out[j])
          out[j][i] = 0.12f * s[j % 2];
    }
    if (active.load() < 1000000000)
      active.fetch_add(audible);
    if (audible)
      quietFrames.store(0);
    else if (quietFrames.load() < 1000000000)
      quietFrames.fetch_add(frames);
  }
};
static bool testQueue() {
  MidiBridge bridge;
  Engine engine(48000);
  engine.cents[0] = -17;
  using M = juce::MidiMessage;
  auto push = [&](const M &message) {
    bridge.handleIncomingMidiMessage(nullptr, message);
  };
  push(M::noteOn(1, 57, 1.f));
  push(M::pitchWheel(1, 12288));
  push(M::controllerEvent(1, 74, 0));
  push(M::controllerEvent(1, 71, 127));
  for (int cc : {1, 25, 26, 27, 28, 29, 30, 31})
    push(M::controllerEvent(1, cc, 127));
  push(M::controllerEvent(1, 91, 127));
  push(M::controllerEvent(1, 16, 0));
  push(M::controllerEvent(1, 17, 1));
  push(M::controllerEvent(1, 18, 127));
  push(M::controllerEvent(1, 19, 127));
  push(M::controllerEvent(1, 20, 64));
  push(M::controllerEvent(1, 21, 0));
  push(M::controllerEvent(1, 22, 127));
  push(M::controllerEvent(1, 23, 127));
  push(M::controllerEvent(1, 24, 96));
  push(M::controllerEvent(1, 73, 0));
  push(M::controllerEvent(1, 72, 0));
  bridge.drain(engine);
  for (int i = 0; i < 1000; ++i)
    engine.tick();
  if (engine.mod.wheel != 1 || engine.mod.group != 2 ||
      engine.mod.pitchCents != 200 || engine.mod.rateHz < 19.99 ||
      engine.mod.auxHz < 19.99 || engine.mod.pwm < .089 ||
      engine.mod.filterOctaves != 4 || engine.mod.auxOctaves != 4)
    return false;
  if (engine.amp.value < .5f || engine.bendCents != 100 ||
      engine.cents[0] != -17 || engine.cutoff != 40 || engine.res != 1 ||
      engine.delay != 1 || engine.res2 != 0 || engine.tracking != 1 ||
      engine.spacing != -3 || engine.timeMs != 780 || engine.spacingMs != 0 ||
      engine.feedback != 0 || !engine.pingPong || !engine.multiTrigger ||
      engine.envAmount != 2 || engine.amp.attack != .002f ||
      engine.amp.release != .002f)
    return false;
  for (int i = 0; i < 256; ++i)
    push(M::noteOn(1, 60, 1.f));
  push(M::noteOff(1, 57));
  bridge.drain(engine);
  for (int i = 0; i < 12000; ++i)
    engine.tick();
  if (bridge.drops != 1 || engine.amp.value != 0)
    return false;
  push(M::noteOn(1, 60, 1.f));
  bridge.drain(engine);
  for (int i = 0; i < 1000; ++i)
    engine.tick();
  return engine.amp.value > .5f;
}

int main(int argc, char **argv) {
  std::string mode = argc > 1 ? argv[1] : "";
  if (mode == "--render")
    return render();
  int route = (mode == "--series" || mode == "--series-test")       ? 0
              : (mode == "--parallel" || mode == "--parallel-test") ? 1
                                                                    : 2;
  bool test = mode == "--series-test" || mode == "--parallel-test" ||
              mode == "--midi-test" || mode == "--narrow-test";
  juce::ScopedJuceInitialiser_GUI init;
  if (mode == "--test-sender" && argc == 3) {
    juce::String name(argv[2]);
    if (!name.startsWith("Bentriarch Test "))
      return 1;
    std::unique_ptr<juce::MidiOutput> output;
    for (int tries = 0; tries < 30 && !output; ++tries) {
      juce::Thread::sleep(50);
      for (auto info : juce::MidiOutput::getAvailableDevices())
        if (info.name == name)
          output = juce::MidiOutput::openDevice(info.identifier);
    }
    if (!output) {
      std::cerr << "Virtual port unavailable\n";
      return 1;
    } else {
      using M = juce::MidiMessage;
      auto send = [&](auto msg) {
        output->sendMessageNow(msg);
        juce::Thread::sleep(100);
      };
      send(M::controllerEvent(1, 102, 1));
      send(M::controllerEvent(1, 103, 7));
      send(M::controllerEvent(1, 104, 32));
      send(M::noteOn(1, 45, 0.7f));
      send(M::noteOn(1, 52, 0.7f));
      send(M::controllerEvent(1, 74, 80));
      send(M::controllerEvent(1, 71, 60));
      send(M::controllerEvent(1, 28, 100));
      send(M::controllerEvent(1, 27, 40));
      send(M::controllerEvent(1, 1, 100));
      send(M::pitchWheel(1, 12288));
      send(M::noteOff(1, 45));
      send(M::noteOn(1, 52, 0.f));
      juce::Thread::sleep(450);
    }
    return 0;
  }
  if (route == 2 && mode != "--preview" && !test && mode != "--live" &&
      mode != "--narrow" && mode != "--inputs") {
    std::cout << "Append --patch FILE to a live mode or preview.\n";
    std::cout << "SoundLab --render | --preview | --inputs | --live [input "
                 "index] | --series [input index] | --parallel [input index] | "
                 "--narrow [input index] | --midi-test | --narrow-test\n";
    return mode.empty() ? 0 : 1;
  }
  if (test) {
    if (!testQueue()) {
      std::cerr << "Queue regression failed\n";
      return 1;
    }
    std::cout
        << "PASS controller mapping, forced overflow release and retrigger\n";
  }
  auto inputs = juce::MidiInput::getAvailableDevices();
  if (mode == "--inputs") {
    std::cout << inputs.size() << " MIDI inputs\n";
    for (int i = 0; i < inputs.size(); i++)
      std::cout << i << " " << inputs[i].name << '\n';
    return 0;
  }
  Preview preview;
  if (argc >= 4 && std::string_view(argv[argc - 2]) == "--patch" && !test) {
    std::ifstream file(argv[argc - 1]);
    if (!file || !readPatch(file, preview.initial)) {
      std::cerr << "Cannot load matrix patch: " << argv[argc - 1] << '\n';
      return 1;
    }
    argc -= 2;
  }
  if (!test && argc > 3)
    return 1;
  preview.route = route;
  preview.narrow = mode == "--narrow" || mode == "--narrow-test";
  preview.live = mode != "--preview";
  const juce::String name = test ? "Bentriarch Test " + juce::Uuid().toString()
                                 : "Bentriarch Sound Lab";
  std::unique_ptr<juce::MidiInput> port;
  if (preview.live) {
    if (!test && argc > 2) {
      auto id = juce::String(argv[2]);
      int i = id.getIntValue();
      if (i < 0 || i >= inputs.size() || id != juce::String(i)) {
        std::cerr << "Invalid MIDI input\n";
        return 1;
      }
      port = juce::MidiInput::openDevice(inputs[i].identifier, &preview.midi);
    } else
      port = juce::MidiInput::createNewDevice(name, &preview.midi);
    if (!port) {
      std::cerr << "MIDI input failed\n";
      return 1;
    }
  }
  juce::AudioDeviceManager devices;
  auto error = devices.initialiseWithDefaultDevices(0, 2);
  if (error.isNotEmpty()) {
    std::cerr << error << '\n';
    return 1;
  }
  devices.addAudioCallback(&preview);
  if (port)
    port->start();
  bool ok = true;
  if (test) {
    juce::ChildProcess sender;
    auto path =
        juce::File::getSpecialLocation(juce::File::currentExecutableFile)
            .getFullPathName();
    ok = sender.start(juce::StringArray{path, "--test-sender", name}) &&
         sender.waitForProcessToFinish(10000) && sender.getExitCode() == 0;
    if (!ok)
      std::cerr << sender.readAllProcessOutput();
    if (ok) {
      ok = preview.midi.processed == 13 && !preview.midi.drops &&
           preview.active > 1000 && preview.quietFrames > 5000;
    }
  } else if (port) {
    std::cerr << "Listening on " << port->getName() << ". Press Return to stop."
              << std::endl;
    std::cin.get();
  } else
    juce::Thread::sleep(2200);
  if (port)
    port->stop();
  devices.removeAudioCallback(&preview);
  if (test && (!preview.synth || preview.synth->matrix.depth[1][7] != -.5f))
    ok = false;
  if (port && !test && preview.synth) {
    std::cout << "# Current matrix routes\n";
    printPatch(std::cout, preview.synth->matrix);
  }
  (port && !test ? std::cerr : std::cout)
      << preview.rate << " Hz, non-silent frames " << preview.active.load()
      << ", trailing silent frames " << preview.quietFrames.load()
      << ", MIDI events " << preview.midi.processed.load() << ", dropped "
      << preview.midi.drops.load() << '\n';
  return ok && (preview.live || preview.active > 1000) ? 0 : 1;
}
