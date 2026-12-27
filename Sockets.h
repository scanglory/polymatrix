#pragma once
// Every socket on the panel, in one table. An input stores where its cable
// comes from, so a patch is a set of ordinary host choices: automation, A/B
// and saved projects need nothing extra. Included in the instrument namespace.
//
// Positions are panel units, measured on the printed panel drawing.
// Order is saved state. Append only.
enum class Signal { sound, movement, pulse, pitch };
struct Socket {
  int x, y;
  const char *label;  // As printed.
  const char *title;  // Module and label, for hosts and screen readers.
  const char *phrase; // An output names what it carries, an input what that does.
};
struct OutSocket : Socket {
  int source;
  Signal kind;
};
enum class Feeds { control, sync, attenuator, attenuatorControl, width, fm, audio, mixer, gate };
struct InSocket : Socket {
  Feeds feeds;
  int index;      // Which target, row or channel.
  unsigned suits; // Signals that give the most predictable result.
};
constexpr unsigned suit(Signal s) { return 1u << int(s); }
constexpr unsigned moves = suit(Signal::movement), sounds = suit(Signal::sound),
                   pulses = suit(Signal::pulse), notes = suit(Signal::pitch);

constexpr OutSocket outSockets[] = {
    {{281, 127, "CV OUT", "Arp/Seq CV out", "the notes the arp is playing"}, ControlVoltage::stepPitch, Signal::pitch},
    {{144, 203, "VEL OUT", "Arp/Seq velocity out", "how hard each step was played"}, ControlVoltage::stepVelocity, Signal::movement},
    {{220, 203, "GATE OUT", "Arp/Seq gate out", "a pulse on every step"}, ControlVoltage::stepGate, Signal::pulse},
    {{570, 127, "NOISE OUT", "Modulation noise out", "hiss"}, ControlVoltage::noise, Signal::sound},
    {{509, 203, "S / H OUT", "Modulation S/H out", "random jumps"}, ControlVoltage::sampleHold, Signal::movement},
    {{630, 203, "WAVE OUT", "Modulation wave out", "a repeating wobble"}, ControlVoltage::mainLfo, Signal::movement},
    {{995, 127, "WAVE OUT", "Oscillator 1 wave out", "oscillator 1's raw tone"}, ControlVoltage::osc1, Signal::sound},
    {{1162, 127, "WAVE OUT", "Oscillator 2 wave out", "oscillator 2's raw tone"}, ControlVoltage::osc2, Signal::sound},
    {{1330, 127, "WAVE OUT", "Oscillator 3 wave out", "oscillator 3's raw tone"}, ControlVoltage::osc3, Signal::sound},
    {{1497, 127, "WAVE OUT", "Oscillator 4 wave out", "oscillator 4's raw tone"}, ControlVoltage::osc4, Signal::sound},
    {{1832, 165, "OUTPUT", "Mixer output", "the mixed sound before the filters"}, ControlVoltage::mixerReturn, Signal::sound},
    {{2180, 127, "VCF 1 OUT", "Filter 1 out", "the sound after filter 1"}, ControlVoltage::filterReturn1, Signal::sound},
    {{2302, 127, "VCF 2 OUT", "Filter 2 out", "the sound after filter 2"}, ControlVoltage::filterReturn2, Signal::sound},
    {{2788, 127, "ENV OUT", "Filter envelope out", "the filter envelope's rise and fall"}, ControlVoltage::filterEG, Signal::movement},
    {{2704, 203, "ENV END OUT", "Filter envelope end out", "a pulse when the filter envelope finishes"}, ControlVoltage::filterEnd, Signal::pulse},
    {{3115, 127, "ENV OUT", "Amplitude envelope out", "the volume envelope's rise and fall"}, ControlVoltage::ampEG, Signal::movement},
    {{3031, 203, "ENV END OUT", "Amplitude envelope end out", "a pulse when the volume envelope finishes"}, ControlVoltage::ampEnd, Signal::pulse},
    {{813, 427, "OUTPUT", "Attenuator 1 output", "whatever went into this attenuator, scaled by its knob"}, ControlVoltage::rowOut1, Signal::movement},
    {{813, 735, "OUTPUT", "Attenuator 2 output", "whatever went into this attenuator, scaled by its knob"}, ControlVoltage::rowOut2, Signal::movement},
    {{2484, 427, "OUTPUT", "Attenuator 3 output", "whatever went into this attenuator, scaled by its knob"}, ControlVoltage::rowOut3, Signal::movement},
    {{2484, 735, "TRI OUT", "LFO triangle out", "a smooth, slow wobble"}, ControlVoltage::auxTriangle, Signal::movement},
    {{2446, 804, "SQUARE OUT", "LFO square out", "an on-off switching wobble"}, ControlVoltage::auxSquare, Signal::movement}};

constexpr InSocket inSockets[] = {
    {{83, 127, "RATE / DIV IN", "Arp/Seq rate in", "speeds the arp up and down"}, Feeds::control, ControlVoltage::arpRate, moves},
    {{448, 127, "RATE IN", "Modulation rate in", "speeds the wobble up and down"}, Feeds::control, ControlVoltage::mainRate, moves},
    {{387, 203, "SYNC IN", "Modulation sync in", "restarts the wobble on every pulse"}, Feeds::sync, 0, pulses},
    {{737, 427, "INPUT", "Attenuator 1 input", "gets turned up, down or upside down by the knob above"}, Feeds::attenuator, 0, moves | sounds | pulses | notes},
    {{775, 496, "CV IN", "Attenuator 1 CV in", "turns this attenuator up and down for you"}, Feeds::attenuatorControl, 0, moves},
    {{737, 735, "INPUT", "Attenuator 2 input", "gets turned up, down or upside down by the knob above"}, Feeds::attenuator, 1, moves | sounds | pulses | notes},
    {{775, 804, "CV IN", "Attenuator 2 CV in", "turns this attenuator up and down for you"}, Feeds::attenuatorControl, 1, moves},
    {{2408, 427, "INPUT", "Attenuator 3 input", "gets turned up, down or upside down by the knob above"}, Feeds::attenuator, 2, moves | sounds | pulses | notes},
    {{2446, 496, "CV IN", "Attenuator 3 CV in", "turns this attenuator up and down for you"}, Feeds::attenuatorControl, 2, moves},
    {{919, 127, "PITCH IN", "Oscillator 1 pitch in", "moves the pitch, and passes on to oscillators 2, 3 and 4"}, Feeds::control, ControlVoltage::pitch1, moves | notes},
    {{1087, 127, "PITCH IN", "Oscillator 2 pitch in", "moves the pitch, and passes on to oscillators 3 and 4"}, Feeds::control, ControlVoltage::pitch2, moves | notes},
    {{1254, 127, "PITCH IN", "Oscillator 3 pitch in", "moves the pitch, and passes on to oscillator 4"}, Feeds::control, ControlVoltage::pitch3, moves | notes},
    {{1421, 127, "PITCH IN", "Oscillator 4 pitch in", "moves oscillator 4's pitch"}, Feeds::control, ControlVoltage::pitch4, moves | notes},
    {{919, 203, "PWM IN", "Oscillator 1 PWM in", "makes a square or pulse wave thin and fat"}, Feeds::width, 0, moves},
    {{1087, 203, "PWM IN", "Oscillator 2 PWM in", "makes a square or pulse wave thin and fat"}, Feeds::width, 1, moves},
    {{1254, 203, "PWM IN", "Oscillator 3 PWM in", "makes a square or pulse wave thin and fat"}, Feeds::width, 2, moves},
    {{1421, 203, "PWM IN", "Oscillator 4 PWM in", "makes a square or pulse wave thin and fat"}, Feeds::width, 3, moves},
    {{995, 203, "LIN FM IN", "Oscillator 1 linear FM in", "adds metallic, bell-like overtones"}, Feeds::fm, 0, sounds},
    {{1162, 203, "LIN FM IN", "Oscillator 2 linear FM in", "adds metallic, bell-like overtones"}, Feeds::fm, 1, sounds},
    {{1330, 203, "LIN FM IN", "Oscillator 3 linear FM in", "adds metallic, bell-like overtones"}, Feeds::fm, 2, sounds},
    {{1497, 203, "LIN FM IN", "Oscillator 4 linear FM in", "adds metallic, bell-like overtones"}, Feeds::fm, 3, sounds},
    {{1604, 165, "NOISE IN", "Mixer noise in", "is heard on the NOISE knob instead of hiss"}, Feeds::audio, 0, sounds},
    {{1680, 127, "OSC 1 IN", "Mixer oscillator 1 in", "is heard on the OSCILLATOR 1 knob instead"}, Feeds::mixer, 0, sounds},
    {{1756, 127, "OSC 2 IN", "Mixer oscillator 2 in", "is heard on the OSCILLATOR 2 knob instead"}, Feeds::mixer, 1, sounds},
    {{1680, 203, "OSC 3 IN", "Mixer oscillator 3 in", "is heard on the OSCILLATOR 3 knob instead"}, Feeds::mixer, 2, sounds},
    {{1756, 203, "OSC 4 IN", "Mixer oscillator 4 in", "is heard on the OSCILLATOR 4 knob instead"}, Feeds::mixer, 3, sounds},
    {{1937, 127, "VCF 1 IN", "Filter 1 in", "goes through filter 1 instead of the mixer"}, Feeds::audio, 1, sounds},
    {{2058, 127, "VCF 2 IN", "Filter 2 in", "goes through filter 2 instead of the mixer"}, Feeds::audio, 2, sounds},
    {{1998, 203, "CUTOFF 1 IN", "Filter cutoff 1 in", "makes the sound brighter and darker"}, Feeds::control, ControlVoltage::cut1, moves | notes},
    {{2119, 203, "CUTOFF 2 IN", "Filter cutoff 2 in", "makes filter 2 brighter and darker on its own"}, Feeds::control, ControlVoltage::cut2, moves | notes},
    {{2241, 203, "ENV AMT IN", "Filter envelope amount in", "changes how far the envelope opens the filters"}, Feeds::control, ControlVoltage::envAmount, moves},
    {{2621, 127, "TRIGGER IN", "Filter envelope trigger in", "starts the filter envelope instead of the keys"}, Feeds::gate, 0, pulses},
    {{2948, 127, "TRIGGER IN", "Amplitude envelope trigger in", "starts each note instead of the keys"}, Feeds::gate, 1, pulses},
    {{2408, 735, "RATE IN", "LFO rate in", "speeds this LFO up and down"}, Feeds::control, ControlVoltage::auxRate, moves},
    {{3259, 165, "FB CV IN", "Delay feedback in", "makes the echoes last longer and shorter"}, Feeds::control, ControlVoltage::feedback, moves},
    {{3335, 127, "INPUT 1", "Delay input 1", "is echoed on the left instead"}, Feeds::audio, 5, sounds},
    {{3411, 127, "INPUT 2", "Delay input 2", "is echoed on the right instead"}, Feeds::audio, 6, sounds},
    {{3335, 203, "TIME 1 IN", "Delay time 1 in", "bends the left echo"}, Feeds::control, ControlVoltage::time1, moves},
    {{3411, 203, "TIME 2 IN", "Delay time 2 in", "bends the right echo"}, Feeds::control, ControlVoltage::time2, moves},
    {{3487, 165, "MIX IN", "Delay mix in", "brings the echoes in and out"}, Feeds::control, ControlVoltage::mix, moves},
    {{3594, 127, "VCA 1 IN", "Output VCA 1 in", "is heard on the left instead of the filters"}, Feeds::audio, 3, sounds},
    {{3670, 127, "VCA 2 IN", "Output VCA 2 in", "is heard on the right instead of the filters"}, Feeds::audio, 4, sounds},
    {{3594, 203, "VCA 1 CV IN", "Output VCA 1 CV in", "turns the left side up and down"}, Feeds::control, ControlVoltage::vca1, moves},
    {{3670, 203, "VCA 2 CV IN", "Output VCA 2 CV in", "turns the right side up and down"}, Feeds::control, ControlVoltage::vca2, moves}};

// Four joined sockets each: one cable in, up to three copies out.
constexpr Socket multSockets[] = {
    {737, 127, "", "Mult 1 socket 1", ""},   {813, 127, "", "Mult 1 socket 2", ""},
    {737, 203, "", "Mult 1 socket 3", ""},   {813, 203, "", "Mult 1 socket 4", ""},
    {2408, 127, "", "Mult 2 socket 1", ""},  {2484, 127, "", "Mult 2 socket 2", ""},
    {2408, 203, "", "Mult 2 socket 3", ""},  {2484, 203, "", "Mult 2 socket 4", ""}};

constexpr int outCount = int(std::size(outSockets)), inCount = int(std::size(inSockets)),
              multCount = int(std::size(multSockets)), plugCount = inCount + multCount;

// Inputs first, then the mult sockets. Both store the far end of their cable.
inline String plugId(int i) {
  return i < inCount ? "plug" + String(i + 1) : "multPlug" + String(i - inCount + 1);
}
inline String plugName(int i) {
  return i < inCount ? inSockets[i].title : multSockets[i - inCount].title;
}
// Zero is empty, then the outputs, then the mult sockets.
inline StringArray plugChoices() {
  StringArray list{"Empty"};
  for (auto &s : outSockets) list.add(s.title);
  for (auto &s : multSockets) list.add(s.title);
  return list;
}

struct Patch {
  std::array<int, plugCount> plugs{};
  // The output driving a mult. The other mult may stand in between, once.
  int driver(int group, bool chained = false) const noexcept {
    for (int j = 0; j < 4; ++j) {
      const int from = plugs[inCount + group * 4 + j];
      if (from > 0 && from <= outCount) return from;
      if (from > outCount && !chained && (from - outCount - 1) / 4 != group)
        return driver(1 - group, true);
    }
    return 0;
  }
  // The output a plug finally hears, one-based. Zero while nothing drives it.
  int origin(int plug) const noexcept {
    const int from = plugs[plug];
    if (from <= outCount) return from;
    int group = (from - outCount - 1) / 4;
    if (int d = driver(group)) return d;
    // A cable between mults works in either direction.
    for (int j = 0; j < 4; ++j) {
      const int other = plugs[inCount + (1 - group) * 4 + j];
      if (other > outCount && (other - outCount - 1) / 4 == group) return driver(1 - group);
    }
    return 0;
  }
  void apply(Engine &e) const noexcept {
    e.sockets = {};
    e.cv.cable = {};
    e.cv.cabled = e.cv.firstCabled = false;
    for (int i = 0; i < inCount; ++i) {
      if (!plugs[i]) continue;
      const int out = origin(i);
      if (!out) continue;
      const int source = outSockets[out - 1].source;
      const int index = inSockets[i].index;
      e.cv.cabled = true;
      e.cv.firstCabled |= source == ControlVoltage::rowOut1;
      switch (inSockets[i].feeds) {
      case Feeds::control: e.cv.cable[index] = source; break;
      case Feeds::sync: e.sockets.sync = source; break;
      case Feeds::attenuator: e.cv.atten[index].source = source; break;
      case Feeds::attenuatorControl: e.cv.atten[index].cv = source; break;
      case Feeds::width: e.sockets.width[index] = source; break;
      case Feeds::fm: e.sockets.fm[index] = source; break;
      case Feeds::audio: e.sockets.audio[index] = source; break;
      case Feeds::mixer: e.sockets.mixer[index] = source; break;
      case Feeds::gate: e.cv.cableGate[index] = source; break;
      }
    }
  }
};
