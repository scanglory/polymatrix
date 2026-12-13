#include "AudioHost.h"
#include "MidiBridge.h"
#include "Preset.h"
#include <iostream>
#include <juce_audio_devices/juce_audio_devices.h>
int render();
static bool testQueue() {
  MidiBridge bridge;
  Engine engine(48000);
  engine.cents[0] = -17;
  using M = juce::MidiMessage;
  auto push = [&](const M &message) {
    bridge.handleIncomingMidiMessage(nullptr, message);
  };
  // Hold can release a chord while a pedal on another channel stays down.
  bridge.setHold(engine, true);
  push(M::controllerEvent(16, 64, 127));
  push(M::noteOn(1, 48, 1.f));
  push(M::noteOff(1, 48));
  bridge.drain(engine);
  bridge.setHold(engine, false);
  if (engine.arp.keyGate())
    return false;
  push(M::noteOn(16, 48, 1.f));
  push(M::noteOff(16, 48));
  push(M::noteOn(1, 48, 1.f));
  push(M::noteOff(1, 48));
  bridge.drain(engine);
  if (!engine.arp.keyGate())
    return false;
  push(M::controllerEvent(16, 64, 0));
  bridge.drain(engine);
  if (engine.arp.keyGate())
    return false;
  push(M::controllerEvent(1, 80, 64));
  push(M::controllerEvent(1, 64, 127));
  push(M::noteOn(1, 48, 1.f));
  push(M::noteOff(1, 48));
  push(M::noteOn(1, 60, 1.f));
  bridge.drain(engine);
  if (engine.assignedPitches() != std::array<float, 4>{48, 48, 60, 60})
    return false;
  push(M::controllerEvent(1, 64, 0));
  bridge.drain(engine);
  if (engine.assignedPitches()[0] != 60)
    return false;
  push(M::noteOff(1, 60));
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
  if (engine.amp.value <= .5f)
    return false;
  push(M::noteOff(1, 60));
  bridge.drain(engine);
  return !engine.arp.keyGate();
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
    std::cout << "Options: --voices 1|2|4 --patch FILE --preset FILE --save "
                 "NEW_FILE\n";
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
        << "PASS channel sustain, Hold, controller mapping, forced overflow release and retrigger\n";
  }
  auto inputs = juce::MidiInput::getAvailableDevices();
  if (mode == "--inputs") {
    std::cout << inputs.size() << " MIDI inputs\n";
    for (int i = 0; i < inputs.size(); i++)
      std::cout << i << " " << inputs[i].name << '\n';
    return 0;
  }
  Preview preview;
  const char *savePath = nullptr;
  const char *inputIndex = nullptr;
  for (int i = 2; i < argc; ++i) {
    std::string_view arg(argv[i]);
    if (test)
      return 1;
    if (!arg.starts_with("--") && !inputIndex && mode != "--preview") {
      inputIndex = argv[i];
      continue;
    }
    if (++i >= argc) {
      std::cerr << "Missing option value\n";
      return 1;
    }
    if (arg == "--patch") {
      std::ifstream file(argv[i]);
      if (!file || !readPatch(file, preview.initial)) {
        std::cerr << "Invalid matrix file\n";
        return 1;
      }
      preview.patchOverride = true;
    } else if (arg == "--preset") {
      if (mode != "--live" && mode != "--preview") {
        std::cerr << "Use --live or --preview with --preset\n";
        return 1;
      }
      std::ifstream file(argv[i]);
      auto preset = readPreset(file, 48000);
      if (!preset) {
        std::cerr << "Invalid preset\n";
        return 1;
      }
      preview.preset = presetText(*preset);
    } else if (arg == "--save")
      savePath = argv[i];
    else if (arg == "--voices") {
      std::string_view n(argv[i]);
      if (n != "1" && n != "2" && n != "4") {
        std::cerr << "Expected 1, 2 or 4 voices\n";
        return 1;
      }
      preview.voices = n[0] - '0';
    } else {
      std::cerr << "Unknown option\n";
      return 1;
    }
  }
  preview.route = route;
  preview.narrow = mode == "--narrow" || mode == "--narrow-test";
  preview.live = mode != "--preview";
  const juce::String name = test ? "Bentriarch Test " + juce::Uuid().toString()
                                 : "Bentriarch Sound Lab";
  std::unique_ptr<juce::MidiInput> port;
  if (preview.live) {
    if (inputIndex) {
      auto id = juce::String(inputIndex);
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
  if (savePath &&
      (!preview.synth || !saveNewPreset(savePath, *preview.synth))) {
    std::cerr << "Cannot create preset. Use a new, writable filename.\n";
    ok = false;
  }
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
