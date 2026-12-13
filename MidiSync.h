#pragma once

// VST3 does not forward realtime bytes through JUCE's ordinary event bus.
// Only virtual ports are created. The host/user owns all connections.
class MidiSync final : private juce::Timer,
                       private juce::Thread,
                       private juce::MidiInputCallback {
  struct Event {
    double ms;
    int byte;
  };
  struct Queue {
    std::array<Event, 512> events;
    juce::AbstractFifo fifo{512};
    void push(Event e) {
      auto write = fifo.write(1);
      if (write.blockSize1)
        events[write.startIndex1] = e;
    }
    bool pop(double deadline, int &byte) {
      int a, b, c, d;
      fifo.prepareToRead(1, a, b, c, d);
      if (!b || events[a].ms > deadline)
        return false;
      byte = events[a].byte;
      fifo.finishedRead(1);
      return true;
    }
  } input, output;
  std::atomic<float> *readMode, *sendMode;
  std::atomic<bool> connected{false};
  bool playing = false;
  int previous = 0;
  double start = 0, sampleMs = 0;
  void timerCallback() override {
    if ((readMode->load() || sendMode->load()) && !isThreadRunning())
      startThread();
  }
  void handleIncomingMidiMessage(juce::MidiInput *,
                                 const juce::MidiMessage &m) override {
    if (m.isMidiClock() || m.isMidiStart() || m.isMidiStop())
      input.push({juce::Time::getMillisecondCounterHiRes(), m.getRawData()[0]});
  }
  void run() override {
    std::unique_ptr<juce::MidiInput> in;
    std::unique_ptr<juce::MidiOutput> out;
    bool started = false;
    auto stop = [&] {
      if (started && out)
        out->sendMessageNow(juce::MidiMessage::midiStop());
      started = false;
    };
    while (!threadShouldExit()) {
      bool read = readMode->load() > 0, send = sendMode->load() > 0;
      if (read && !in) {
        in = juce::MidiInput::createNewDevice(name + " In", this);
        if (in)
          in->start();
      } else if (!read && in) {
        in->stop();
        in.reset();
      }
      if (send && !out) {
        out = juce::MidiOutput::createNewDevice(name + " Out");
        connected.store(out != nullptr);
      } else if (!send && out) {
        connected.store(false);
        stop();
        out.reset();
      }
      int byte;
      while (output.pop(out ? juce::Time::getMillisecondCounterHiRes() : 1.e20,
                        byte))
        if (out) {
          out->sendMessageNow(juce::MidiMessage(byte));
          if (byte != 0xf8)
            started = byte == 0xfa;
        }
      if (!send && !read)
        break;
      wait(out ? 1 : 25);
    }
    stop();
    if (in)
      in->stop();
  }

public:
  const juce::String name =
      "Bentriarch Clock " + juce::Uuid().toString().substring(0, 6);
  int receive = 0, transmit = 0, transport = -1;
  explicit MidiSync(State &s)
      : Thread("Bentriarch MIDI clock"),
        readMode(s.getRawParameterValue("midiClockIn")),
        sendMode(s.getRawParameterValue("midiClockOut")) {
    startTimer(100);
  }
  ~MidiSync() override {
    stopTimer();
    stopThread(-1);
  }
  void release() {
    if (playing && previous == 2)
      output.push({juce::Time::getMillisecondCounterHiRes(), 0xfc});
    playing = false;
    previous = receive = transmit = 0;
  }
  void begin(double rate, int frames, bool offline, bool patched, bool gate,
             bool reset) {
    int mode = offline || patched ? 0 : int(readMode->load());
    if (mode != receive || reset || gate)
      transport = -1;
    receive = mode;
    transmit = !offline && connected.load() ? int(sendMode->load()) : 0;
    if (!receive && !transmit && !previous && !input.fifo.getNumReady())
      return;
    sampleMs = 1000. / rate;
    start = juce::Time::getMillisecondCounterHiRes();
    // Reconstruct the preceding callback interval, retaining sub-block spacing.
    deadline = start - frames * sampleMs;
    // Discard stale ticks after a suspended host resumes.
    int ignored;
    double discard = !receive || reset ? start : deadline - 100.;
    while (input.pop(discard, ignored)) {}

    if (previous == 2 && playing && transmit != 2)
      output.push({start, 0xfc});
    if (transmit != previous)
      playing = false;
    previous = transmit;
  }
  double deadline = 0;
  bool next(int pos, int &byte) {
    return receive && input.pop(deadline + pos * sampleMs, byte);
  }
  void emit(int pos, bool active, bool pulse) {
    if (!transmit)
      return;
    double time = start + pos * sampleMs;
    if (transmit == 2 && active != playing)
      output.push({time, active ? 0xfa : 0xfc});
    playing = active;
    if (pulse)
      output.push({time, 0xf8});
  }
};
