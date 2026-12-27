#pragma once
#include "Arpeggiator.h"
#include "DelayClock.h"
#include "Filter.h"
#include "ClockOutput.h"
#include "Matrix.h"
#include "WavePatch.h"
#include "MixerModel.h"
#include "OscillatorDrift.h"
#include "Modulation.h"
#include "StereoDelay.h"
#include "UtilityAudio.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

// One shared gate, filter pair and VCA. Construct/reset off the audio thread.
// Controls and MIDI are written by the render thread at sample boundaries.
struct Engine {
  Arpeggiator arp;
  PulseClock pulseClock;
  ClockOutput clockOut, midiOut;
  bool followMidi = false, midiEdge = false, sendMidi = false, midiPulse = false;
  int clockPPQN = 0;
  Modulation mod;
  using CV = ControlVoltage;
  CV cv;
  enum MirrorMode { legacyCV, separateCV, keysToSteps, stepsToKeys, followActive };
  int mirrorMode = separateCV;
  UtilityAudio audioBus;
  bool utilityOversampling = true;
  int modSync = 0, stepInput = 0, resetInput = 0, runInput = 0, arpDivision = 0;
  float expressionPedal = 0;
  bool clockHigh = false, runHigh = false;
  static constexpr double arpDurations[]{0, .125, 1. / 6, .25, 1. / 3, .5, 1};
  double externalBeats() const {
    int div = arpDivision ? arpDivision : 3;
    int shift = int(std::round(cv.values[CV::arpRate] * 5));
    return arpDurations[std::clamp(div - shift, 1, 6)];
  }
  double arpSpeed() const {
    float cvRate = cv.values[CV::arpRate];
    if (!cvRate)
      return arp.stepHz;
    if (!arpDivision)
      return std::clamp(arp.stepHz * std::exp2(4. * cvRate), .25, 30.);
    int dest = std::clamp(arpDivision - int(std::round(cvRate * 5)), 1, 6);
    return arp.stepHz * arpDurations[arpDivision] / arpDurations[dest];
  }
  std::array<int, 2> previousTrigger{};
  std::array<bool, 2> gateHigh{}, multAttack{};
  std::array<float, 2> droneCV{};
  float separateFeedback = 0;
  bool offsetPulses = false;
  float widthBlend = 0;
  WavePatch wavePatch;
  bool freeWaves = false;
  float waveBlend = 0;
  std::array<int, 4> pwmSource{};
  std::array<float, 2> preVolume{};
  Matrix matrix;
  std::array<int, 4> mixerSource{}, fmSource{}, gainSource{};
  std::array<float, 4> fmHz{}, pulseDepth{}, gainDepth{}, oscTap{};
  std::array<float, 2> external{}, delayTap{};
  // Panel cables into the sound path. Each holds a control source id, zero
  // while empty, and takes over from the matching menu while plugged in.
  struct Sockets {
    std::array<int, 7> audio{}; // Noise, VCF 1/2, VCA 1/2, delay 1/2.
    std::array<int, 4> mixer{}, fm{}, width{};
    int sync = 0;
  } sockets;
  static constexpr int socketBase = 16;
  float syncWire = 0;
  std::array<int, 7> jack{}, priorJack{};
  std::array<float, 7> jackFade{}, lastJack{};
  std::array<float, 2> vcfTap{};
  float mixTap = 0;
  bool hqDrive = false;
  OscillatorDrift oscillatorDrift;
  bool organicDrift=false;
  float driftBlend=0;
  float driveBlend = 0;
  MixerModel::Integral symmetricDrive, asymmetricDrive;
  float asymmetric = 0; // Share of the asymmetric mixer output, 0 to 1.
  MixerModel::Curve mixerCurve = MixerModel::original;
  MixerModel::Curve currentCurve = MixerModel::original;
  float mixerTaper = 3.f, noisePower = 3.f;
  std::array<MixerModel::Channel, 5> mixerLevels{};
  float pitchVariance = 0, noiseHighPass = 0, instrumentLevel = 0;
  std::array<float, 128> tuning{}, soundingTuning{}, noteVariation{};
  std::uint32_t tuningSeed = 0x54ea75d1u;
  float modelMix = 0, noiseLP = 0, noisePole = 0, extGain = 0;
  std::array<float, 2> outputDC{};
  std::array<float, 4> taperedLevel{};
  float velocity = 0, pressure = 0, velocityDepth = 0, pressureDepth = 0;
  int velocityTarget = 6, pressureTarget = 6;
  int candidate = 0, factor = 2, route = 2, wave = 0, count = 4;
  float cutoff = 2000, res = 0.3f, drive = 1, noise = 0, drift = 0, detune = 3,
        delay = 0, envAmount = 0;
  std::array<float, 4> cents{}, gain{1, 1, 1, 1};
  std::array<int, 4> oscillatorWave{-1, -1, -1,
                                    -1}; // -1 follows the global selector
  std::array<bool, 3> hardSync{};
  bool wideFilter = false, resonanceBoost = false;
  bool stageSaturation = false;
  float stageMix = 0, boostMix = 0;
  bool harmonicTop = true;
  int sourceFactor = 4; // oscillator and mixer, fixed per run
  // Keep the MIDI source normalized independently of oscillator pitch range.
  float bendCents = 0, bendRange = 2;
  bool filterNoiseOut = true;
  float res2 = -1;       // negative links filter 2 to filter 1
  float tracking = 0;    // octaves per octave, pivot A3, newest held note
  float spacing = 0.35f; // first cutoff offset in octaves
  float feedback = 0.45f, depthMs = 2.0f;
  DelayClock delayClock;
  int delayCircuit = 0;
  float timeMs = 312, spacingMs = -77;
  bool pingPong = false, multiTrigger = false;
  int vcaMode = 0;
  float volume = 1, glideMs = 0;
  bool legatoGlide = false, gatedGlide = false;
  int glideType = 0;
  void setPriority(int policy) noexcept {
    if (priority == policy)
      return;
    priority = policy;
    if (held && voicesMode == 1)
      assign();
  }
  float currentPitch(int i) const noexcept { return glidePitch[i]; }
  int otherRoute = -1;
  float routeAmount = 0;
  bool resetPhase = false; // first note after complete release only

  struct ADSR {
    float attack, decay, sustain,
        release; // times in seconds, sustain normalized
    bool curved = false, morphing = false;
    float value = 0, step = 0;
    int remaining = 0;
    double multiplier = 0, accumulator = 0, destination = 0;
    // Normalized exponential reaches its exact endpoint at the stage time.
    void segment(float seconds, float dt, float end,
                 double curvature) noexcept {
      remaining = std::max(1, int(std::lround(seconds / dt)));
      multiplier = std::exp(-curvature / remaining);
      destination = value + (end - value) / (1 - std::exp(-curvature));
      accumulator = value;
    }
    enum Stage { idle, rise, fall, hold, tail } stage = idle;
    void start(float dt) noexcept {
      stage = rise;
      if (curved)
        segment(attack, dt, 1, 2);
      step = (1 - value) * dt / std::max(dt, attack);
    }
    void stop(float dt) noexcept {
      stage = tail;
      if (curved)
        segment(release, dt, 0, 5);
      step = value * dt / std::max(dt, release);
    }
    float next(float dt) noexcept {
      if (curved) {
        if (stage == hold)
          value += (sustain - value) * std::min(1.f, dt * 250.f);
        if (stage == idle || stage == hold)
          return value;
        accumulator = destination + (accumulator - destination) * multiplier;
        value = float(accumulator);
        if (--remaining == 0) {
          if (stage == rise) {
            value = 1;
            stage = fall;
            segment(decay, dt, sustain, 4);
          } else if (stage == fall) {
            // The decay target was latched at the end of attack. If the
            // macro moved, approach the current sustain through hold's slew.
            if (!morphing || std::abs(value-sustain) < 1.e-6f)
              value = sustain;
            stage = hold;
          } else {
            value = 0;
            stage = idle;
          }
        }
        return value;
      }
      switch (stage) {
      case rise:
        if ((value += step) >= 1) {
          value = 1;
          stage = fall;
        }
        break;
      case fall:
        if ((value -= (1 - sustain) * dt / std::max(dt, decay)) <= sustain) {
          value = sustain;
          stage = hold;
        }
        break;
      case tail:
        if ((value -= step) <= 0) {
          value = 0;
          stage = idle;
        }
        break;
      default:
        break;
      }
      return value;
    }
  };
  ADSR amp{0.008f, 0.15f, 0.76f, 0.18f}, contour{0.025f, 0.35f, 0.25f, 0.20f};

  explicit Engine(double sampleRate, float duty = 0.25f)
      : rate(static_cast<float>(sampleRate)), dt(1 / rate),
        alpha(1 - std::exp(-dt / 0.004f)), delayLine(rate) {
    pulseWidth = std::clamp(duty, 0.05f, 0.95f);
    for (int k = 1; k <= 40; ++k) {
      pulseSin[k] = std::sin(tau * k * pulseWidth);
      pulseCos[k] = std::cos(tau * k * pulseWidth);
    }
  }

  bool releaseChord = true;
  float gateHoldMs = 0;
  std::array<int, 4> gateTail{};
  int voiceLimit() const noexcept { return voicesMode; }
  float duty() const noexcept { return pulseWidth; }
  const std::array<float, 4> &assignedPitches() const noexcept { return pitch; }
  // Zero preserves the original stacked sound. Other modes reserve oscillator
  // slots until release and steal the oldest sounding key when full.
  void setAllocation(int policy) noexcept {
    if (policy == allocation)
      return;
    // Rotation, update and recall govern future events. Rebuilding here
    // would move held notes between differently tuned oscillator slots.
    if (policy && allocation && (policy >= 7) == (allocation >= 7)) {
      allocation = policy;
      return;
    }
    if (held)
      gateTail = {};
    firstLift.valid = false;
    allocation = policy;
    rebuildSlots();
    if (held)
      assign();
  }
  bool voiceActive(int i) const noexcept {
    if (!held && played)
      return releasedVoices[i];
    return slotActive(i);
  }
  bool slotActive(int i) const noexcept {
    if (paired())
      return assigned[i] >= 0;
    return !allocation || voicesMode == 1 ||
           assigned[voicesMode == 2 ? i / 2 : i] >= 0;
  }
  void setVoices(int mode) noexcept {
    if (mode == voicesMode || (mode != 1 && mode != 2 && mode != 4))
      return;
    if (held)
      gateTail = {};
    firstLift.valid = false;
    voicesMode = mode;
    rebuildSlots();
    if (held)
      assign();
  }
  void on(int midi) noexcept {
    if (midi < 0 || midi > 127)
      return;
    firstLift.valid = false;
    if (!held)
      gateTail = {};
    if (!held || multiTrigger) {
      if (resetPhase && amp.stage == ADSR::idle)
        phase = {};
      if (cv.gateFor(1) == CV::keys)
        amp.start(dt);
      if (cv.gateFor(0) == CV::keys)
        contour.start(dt);
    }
    tuningSeed = 1664525u * tuningSeed + 1013904223u;
    soundingTuning[midi] = tuning[midi];
    noteVariation[midi] =
        pitchVariance * (float(tuningSeed >> 8) / 8388608.f - 1);
    erase(midi);
    if (allocation && voicesMode > 1 && !paired()) {
      if (!held) {
        assigned.fill(-1);
        if ((allocation - 1) % 3 != 1)
          rotation = 0;
      }
      allocate(midi);
    }
    notes[held++] = midi;
    if (paired())
      pairPress(midi);
    assign(held > 1);
  }
  void off(int midi) noexcept {
    if (!held)
      return;
    // MIDI note-offs and pedal lifts at one sample are a single release
    // when they empty the keyboard. Keep ordinary partial releases immediate.
    if (releaseChord && held > 1 && !firstLift.valid)
      firstLift = {true, trackingNote, assigned, gateTail, remainingGlide,
                   duration, curve, pitch, glidePitch, origin, increment};
    std::array<bool, 4> before{};
    for (int i = 0; i < 4; i++)
      before[i] = voiceActive(i);
    erase(midi);
    if (held) {
      if (paired())
        pairLift(midi);
      else if (allocation && voicesMode > 1)
        for (int &key : assigned)
          if (key == midi) {
            key = -1;
            if (allocation > 3)
              for (int j = held - 1; j >= 0; j--) {
                if (std::find(assigned.begin(), assigned.end(), notes[j]) ==
                    assigned.end()) {
                  key = notes[j];
                  break;
                }
              }
          }
      assign();
      for (int i = 0; i < 4; i++)
        if (before[i] && !voiceActive(i))
          gateTail[i] = int(std::lround(rate * gateHoldMs * .001));
    } else {
      if (firstLift.valid) {
        trackingNote = firstLift.tracking;
        assigned = firstLift.slots;
        gateTail = firstLift.tails;
        remainingGlide = firstLift.remaining;
        duration = firstLift.length;
        curve = firstLift.shape;
        pitch = firstLift.notes;
        glidePitch = firstLift.current;
        origin = firstLift.from;
        increment = firstLift.step;
        firstLift.valid = false;
      }
      // Freeze the oscillator gates for the shared VCA release even if
      // automation changes the voice count before the next attack.
      for (int i = 0; i < 4; ++i)
        releasedVoices[i] = slotActive(i);
      if (cv.gateFor(1) == CV::keys)
        amp.stop(dt);
      if (cv.gateFor(0) == CV::keys)
        contour.stop(dt);
    }
  }

  // Channels 1/2 are host audio, 3 is reserved for MIDI clock. Read
  // utility outputs before updating them so feedback is causal.
  static constexpr int firstClockRow = 4, firstSyncRow = 8;
  float logicInput(int input) const noexcept {
    return input >= firstClockRow ? cv.timingSignal(input-firstClockRow) : external[input-1];
  }
  std::array<float, 2> tick() noexcept {
    cv.firstToClock = modSync == firstSyncRow || stepInput == firstClockRow ||
                      resetInput == firstClockRow || runInput == firstClockRow ||
                      delayClock.source == DelayClock::firstRow;
    if (delayClock.source >= DelayClock::firstRow)
      delayClock.rowSignal = cv.timingSignal(delayClock.source - DelayClock::firstRow);
    if (runInput) {
      float gate = logicInput(runInput);
      if (gate > .36f)
        runHigh = true;
      if (gate < .1f)
        runHigh = false;
      arp.enable(*this, runHigh);
    }
    int clockSource = stepInput ? stepInput : followMidi ? 3 : 0;
    int resolution = stepInput ? clockPPQN : followMidi ? 24 : 0;
    bool changed = pulseClock.select(clockSource, resolution);
    if (changed)
      clockHigh = false;
    arp.setExternal(clockSource != 0, changed);
    bool edge = clockSource == 3 && midiEdge;
    midiEdge = false;
    if (stepInput) {
      float pulse = logicInput(stepInput);
      if (pulse < .18f)
        clockHigh = false;
      if (pulse > .36f && !clockHigh)
        edge = clockHigh = true;
    } else
      clockHigh = false;
    bool reset = resetInput && logicInput(resetInput) > .25f;
    bool incomingEdge = edge;
    double hz = arpSpeed();
    if (pulseClock.ppqn) {
      edge = pulseClock.tick(edge, rate, externalBeats(), arp.swing);
      if (pulseClock.period)
        hz = pulseClock.hz;
      arp.tick(*this, rate, edge, reset,
               pulseClock.period ? pulseClock.gateHz : hz, true);
    } else {
      arp.tick(*this, rate, edge, reset, hz);
    }
    firstLift.valid = false; // Include sequencer events on this sample.
    // Division and swing affect the steps, not the master pulse output.
    // In Free mode one step represents a sixteenth note.
    double quarters = arpDivision ? arp.stepHz * arpDurations[arpDivision]
                                  : hz * .25;
    clockOut.tick(rate, quarters, arp.patternPlaying(), arp.rephased,
                  clockSource, resolution, incomingEdge, arpDivision ? externalBeats() : .25);
    if (sendMidi) {
      midiOut.ppqn = 24;
      midiOut.continuous = clockOut.continuous;
      midiPulse = midiOut.tick(rate, quarters, arp.patternPlaying(), arp.rephased,
                               clockSource, resolution, incomingEdge, arpDivision ? externalBeats() : .25);
    }
    auto &volts = cv.values;
    bool sync = sockets.sync ? syncWire > .25f
                : modSync == 1   ? arp.sounding >= 0
                : modSync == 2 ? arp.clockGate()
                : modSync == 3 ? arp.keyGate()
                : modSync == 4 ? contour.stage == ADSR::idle
                : modSync == 5 ? amp.stage == ADSR::idle
                : modSync >= firstSyncRow ? cv.timingSignal(modSync-firstSyncRow) > .25f
                               : modSync >= 6 && external[modSync - 6] > .25f;
    float noiseCV = float(seed >> 8) / 8388608.f - 1;
    // The CV tap uses the previous frame. Its matching low-pass state
    // was computed with that same seed, before this frame advances it.
    if (filterNoiseOut)
      noiseCV -= noiseLP;
    auto motion = mod.next(dt, alpha, volts[CV::mainRate], volts[CV::auxRate],
                           sync, noiseCV, arp.sampleEdge);
    CV::Inputs signals{1,
                       motion.sine,
                       motion.triangle,
                       contour.value,
                       amp.value,
                       float(contour.stage == ADSR::idle),
                       float(amp.stage == ADSR::idle),
                       float(held > 0),
                       mod.wheel,
                       velocity,
                       pressure,
                       external[0],
                       external[1],
                       previousOsc[0],
                       previousOsc[1],
                       previousOsc[2],
                       previousOsc[3],
                       noiseCV,
                       std::clamp((trackingNote - 60.f) / 60.f, -1.f, 1.f),
                       motion.sampleHold,
                       motion.auxTri,
                       motion.auxSquare,
                       arp.lastVelocity,
                       arp.lastPitch,
                       float(arp.sounding >= 0),
                       float(arp.clockGate()),
                       expressionPedal,
                       mixTap,
                       vcfTap[0],
                       vcfTap[1],
                       delayTap[0],
                       delayTap[1],
                       preVolume[0],
                       preVolume[1],
                       float(clockOut.high)};
    // Snapshot all utility outputs before evaluating any row. Links are
    // causal even for self-patches and independent of the panel row order.
    for (int i = 0; i < CV::rows; ++i)
      signals[CV::rowOut1 + i] = cv.output[i];
    // Switch all three jacks together before utilities and audio branches.
    // Rests and closed gates are still part of the running sequence.
    if (mirrorMode != legacyCV) {
      signals[CV::keyboard] = float(arp.keyGate());
      signals[CV::keyPitch] = arp.keyPitch;
      signals[CV::velocity] = arp.keyVelocity;
      if (arp.patternPlaying()) {
        if (mirrorMode == stepsToKeys || mirrorMode == followActive) {
          signals[CV::keyboard] = signals[CV::stepGate];
          signals[CV::keyPitch] = signals[CV::stepPitch];
          signals[CV::velocity] = signals[CV::stepVelocity];
        }
      } else if (mirrorMode == keysToSteps || mirrorMode == followActive) {
        signals[CV::stepGate] = signals[CV::keyboard];
        signals[CV::stepPitch] = signals[CV::keyPitch];
        signals[CV::stepVelocity] = signals[CV::velocity];
      }
    }
    // Taps still contain the preceding frame. Bound only the feedback copy,
    // leaving host taps and the direct signal path unchanged.
    for (int i = CV::mixerReturn; i < CV::sourceCount; ++i)
      signals[i] = std::clamp(signals[i], -1.f, 1.f);
    wavePatch.prepare(cv, first ? 1.f : alpha);
    cv.process(signals, first ? 1.f : alpha);
    syncWire = sockets.sync ? cv.wire(sockets.sync, signals) : 0.f;
    audioBus.oversample = utilityOversampling && sourceFactor == 4;
    audioBus.process(cv, signals, alpha, tau * 7 * dt, first);
    for (int i = 0; i < 2; i++) {
      auto &eg = i == 0 ? contour : amp;
      int gate = cv.gateFor(i);
      bool changed = previousTrigger[i] != gate;
      previousTrigger[i] = gate;
      if (changed || eg.stage != ADSR::rise)
        multAttack[i] = false;
      if (gate == CV::keys) {
        if (changed) {
          if (held)
            eg.start(dt);
          else if (eg.stage != ADSR::idle && eg.stage != ADSR::tail)
            eg.stop(dt);
        }
        gateHigh[i] = false;
        continue;
      }
      bool high = cv.high(gate, signals);
      // An end-to-own-trigger patch goes low on the very next sample.
      // Latch that pulse through attack, then release from the peak.
      if (eg.stage == ADSR::rise && !changed) {
        const bool routedLoop = gate == CV::cableBase + CV::filterEnd + i ||
            gate >= CV::route1 && gate <= CV::route3 &&
            cv.atten[gate - CV::utility1].source == CV::filterEnd + i;
        if (gate == CV::fromFilterEnd + i || routedLoop || multAttack[i])
          high = true;
      }
      if (high && (changed || !gateHigh[i])) {
        // Only stretch an edge that depended on the envelope's own end pulse.
        multAttack[i] = gate == CV::multFilter+i && cv.gateSum(i,true)<=.2875f;
        eg.start(dt);
      }
      if (!high && (changed || gateHigh[i]) && eg.stage != ADSR::idle &&
          eg.stage != ADSR::tail)
        eg.stop(dt);
      gateHigh[i] = high;
    }
    float amplitude = amp.next(dt), shape = contour.next(dt);
    Matrix::Values expression{};
    expression[velocityTarget] += velocity * velocityDepth;
    expression[pressureTarget] += pressure * pressureDepth;
    const auto &patch =
        matrix.process({motion.sine, motion.triangle, shape, amplitude,
                        mod.depth(), bendCents / 200.f},
                       alpha, expression);
    for (int i = 0; i < 4; ++i)
      motion.cents[i] += 200 * patch[i] + 6000 * volts[CV::pitch1 + i];
    motion.width = std::clamp(motion.width + .09f * patch[4], -.09f, .09f);
    motion.octaves += 4 * patch[6];
    // Keep the decimation path fixed even when the moving edge crosses 20%.
    std::array<float, 8> controls{0,           mod.depth(),    velocity,
                                  pressure,    shape,          amplitude,
                                  motion.sine, motion.triangle};

    oscTap = {};

    float spread = smooth(det, detune), wander = smooth(driftAmount, drift);
    oscillatorDrift.tick(rate);
    smooth(driftBlend,float(organicDrift));
    if(std::abs(driftBlend-float(organicDrift))<.00005f)
      driftBlend=float(organicDrift);
    for (int i = 0; i < 4; ++i) {
      int shapeIndex = oscillatorWave[i] < 0 ? wave : oscillatorWave[i];
      for (int j = 0; j < 5; ++j)
        smooth(blendWeights[i][j], j == shapeIndex ? 1.f : 0.f);
    }
    int os = sourceFactor == 8   ? 8
             : sourceFactor == 4 ? 4
             : sourceFactor == 2 ? 2
                                 : 1;
    std::array<float, 4> steps{}, character{};
    int n = std::clamp(count, 1, 4);
    for (int i = 0; i < 4; ++i) {
      // Independent slow pitch wander. Detune is the outer pair's offset in
      // cents.
      lfo[i] += dt * (0.13f + 0.057f * i);
      if (lfo[i] >= 1)
        lfo[i] -= 1;
      float motionCents=std::sin(tau*lfo[i]);
      if(driftBlend>0)
        motionCents=std::lerp(motionCents,oscillatorDrift.value(i,rate),driftBlend);
      // Component spread plus slow waveform movement. The per-oscillator
      // offsets are voicing choices, independent of the drive and noise paths.
      if (driftBlend > 0 && wander > 0) {
        constexpr float trim[] = {.72f, -.55f, .43f, -.68f};
        character[i] = driftBlend * std::min(wander / 6.f, 1.f) *
                       (trim[i] + .28f * oscillatorDrift.value((i+1)%4, rate));
      }
      float offset = bendCents * (.5f * bendRange) + cents[i] + motion.cents[i] +
                     (n == 1 ? 0 : spread * (2.f * i / (n - 1) - 1)) +
                     wander * motionCents;
      offset += noteVariation[int(pitch[i])];
      const float tunedTarget = pitch[i] + soundingTuning[int(pitch[i])];
      if (remainingGlide[i] > 0 && glideMs > 0) {
        if (!gatedGlide || held) {
          if (curve[i] == 0)
            glidePitch[i] += (tunedTarget - glidePitch[i]) / remainingGlide[i];
          else {
            // Evaluate from the original interval to avoid rounding drift on slow slides.
            double t = double(duration[i] - remainingGlide[i] + 1) / duration[i];
            double fraction = curve[i] == 1 ? t : (1. - std::exp(-5. * t)) / (1. - std::exp(-5.));
            glidePitch[i] = float(origin[i] + (tunedTarget - origin[i]) * fraction);
          }
          --remainingGlide[i];
        }
      } else {
        remainingGlide[i] = 0;
        glidePitch[i] = tunedTarget;
      }
      float hz = 440 * std::exp2((glidePitch[i] - 69 + offset * 0.01f) / 12);
      steps[i] = smooth(increment[i], std::clamp(hz * dt, 1e-7f, 0.45f)) / os;
      auto amount = gainDepth[i];
      auto scale = gainSource[i] == 0 ? 1.f
                                      : 1.f - std::abs(amount) +
                                            amount * controls[gainSource[i]];
      // Before the first keyboard note, Drone and external gates still
      // need a source. Open the first key group only, never a stolen key.
      bool idleSource = !held && !played &&
                        (vcaMode == 2 || cv.gateFor(1) != CV::keys) &&
                        (paired() || i < 4 / voicesMode);
      bool active = voiceActive(i) || idleSource;
      if (active)
        gateTail[i] = 0;
      bool audible = i < n && (active || gateTail[i] > 0);
      if (held && gateTail[i] > 0)
        --gateTail[i];
      smooth(level[i], audible ? gain[i] * scale : 0.f);
      smooth(taperedLevel[i],
             audible ? mixerLevels[i].gain(gain[i], mixerTaper) * scale : 0.f);
      smooth(fmAmount[i], fmHz[i]);
      smooth(widthAmount[i], pulseDepth[i]);
    }
    seed = 1664525u * seed + 1013904223u;
    auto select = [&](int i, float normal, float vcf1 = 0, float vcf2 = 0) {
      int id = sockets.audio[i] ? socketBase + sockets.audio[i] : jack[i];
      // Sound sources take the sample being built, others the last frame.
      const int from = id - socketBase;
      float y = id > socketBase
                    ? (from >= CV::osc1 && from <= CV::osc4
                           ? (i == 0 ? previousOsc[from - CV::osc1] : oscTap[from - CV::osc1])
                       : from == CV::mixerReturn && i > 0 ? mixTap
                       : from == CV::filterReturn1 && i > 1 ? vcf1
                       : from == CV::filterReturn2 && i > 2 ? vcf2
                                                            : cv.wire(from, signals))
                : id == 0   ? normal
                : id == 1 ? 0.f
                : id < 4  ? external[id - 2]
                : id < 8  ? (i == 0 ? previousOsc[id - 4] : oscTap[id - 4])
                : id == 8 ? mixTap
                : id == 9 ? vcf1
                          : vcf2;
      if (!first && priorJack[i] != id)
        jackFade[i] = lastJack[i] - y;
      priorJack[i] = id;
      lastJack[i] = y + jackFade[i];
      jackFade[i] *= 1 - alpha;
      return audioBus.feed(UtilityAudio::noise + i, lastJack[i]);
    };
    auto moveLimit = [&](float &v, float to) {
      if (v != to && std::abs(smooth(v, to) - to) < .00005f)
        v = to;
    };
    moveLimit(currentCurve.negative, mixerCurve.negative);
    moveLimit(currentCurve.positive, mixerCurve.positive);
    moveLimit(currentCurve.knee, mixerCurve.knee);
    float blend = smooth(modelMix, asymmetric);
    if (std::abs(blend - float(asymmetric)) < .00005f)
      blend = modelMix = float(asymmetric);
    smooth(driveBlend,hqDrive ? 1.f : 0.f);
    if(std::abs(driveBlend-float(hqDrive))<.00005f) driveBlend=float(hqDrive);
    if(!driveBlend || blend==1) symmetricDrive.ready=false;
    if(!driveBlend || blend==0) asymmetricDrive.ready=false;
    float noiseLevel = smooth(hiss, noise);
    float white = float(seed >> 8) / 8388608.f - 1;
    float pole = smooth(
        noisePole,
        noiseHighPass > 0 ? 1.f - std::exp(-tau * noiseHighPass * dt) : 0.f);
    // Decay the filter state when returning to full bandwidth.
    if (noiseHighPass > 0)
      noiseLP += pole * (white - noiseLP);
    else
      noiseLP *= 1 - alpha;
    float noiseInput = select(0, white - noiseLP);
    float ext =
        .5f * (external[0] + external[1]) * smooth(extGain, instrumentLevel);
    float noiseSample = noiseLevel * noiseInput + ext;
    // Noise already smooths its level before tapering. Slew the power too.
    smooth(noisePower, mixerTaper);
    if (std::abs(noisePower - mixerTaper) < .00005f)
      noisePower = mixerTaper;
    float coloredInput = mixerLevels[4].gain(noiseLevel, noisePower) * noiseInput + ext;
    const float inputGain =
        0.34f * smooth(pre, drive) * std::exp2(3 * patch[5]);
    float bias = smooth(widthBlend, offsetPulses ? 1.f : 0.f);
    if (std::abs(bias - float(offsetPulses)) < .0001f)
      bias = widthBlend = float(offsetPulses);
    int subFrame = 0;
    auto source = [&]() noexcept {
      float sum = noiseSample, colored = coloredInput;
      std::array<float, 4> current{};
      auto input = [&](int index) {
        if (index >= 1 && index <= 4)
          return previousOsc[index - 1];
        if (index == 5 || index == 6)
          return external[index - 5];
        if (index == 7)
          return motion.sine;
        if (index == 8)
          return motion.triangle;
        if (index > socketBase) {
          const int from = index - socketBase;
          return from >= CV::osc1 && from <= CV::osc4 ? previousOsc[from - CV::osc1]
                                                      : cv.wire(from, signals);
        }
        return 0.f;
      };
      if (wavePatch.used)
        wavePatch.tick(cv, signals, previousOsc);
      // Fraction of this oversample remaining after the preceding reset.
      // A forced restart also supplies an edge to the next linked oscillator.
      double remainder = -1;
      for (int i = 0; i < 4; ++i) {
        float inc = steps[i];
        float modulator = sockets.fm[i]
                              ? input(socketBase + sockets.fm[i])
                              : wavePatch.select(2*i, input(fmSource[i]), alpha / os);
        if (fmAmount[i] != 0) {
          fmDC[i] += (modulator - fmDC[i]) * (dt * 12.f / os);
          inc = std::clamp(inc + (modulator - fmDC[i]) * fmAmount[i] * dt / os,
                           1.e-7f / os, .45f / os);
        }
        float pwm = pwmSource[i] ? input(pwmSource[i] - 1) : modulator;
        pwm = sockets.width[i] ? input(socketBase + sockets.width[i])
                               : wavePatch.select(2*i+1, pwm, alpha / os);
        float shift =
            std::clamp(motion.width + pwm * widthAmount[i], -.45f, .45f);
        // Fade the second harmonic before Nyquist, including FM excursions.
        const float color = character[i] * std::clamp((.24f - inc * os) * 16.f, 0.f, 1.f);
        const float skew = .009f * color;
        float offsetWidth = std::clamp(shift + bias * .0046f + skew, -.45f, .45f);
        float duty =
            std::clamp(pulseWidth - bias * .00265625f + shift + skew, .05f, .95f);
        float p = static_cast<float>(phase[i]),
              q = p < 0.5f ? p + 0.5f : p - 0.5f;
        float edge = blep(p, inc);
        float saw = 2 * p - 1 - edge;
        float square = (p < 0.5f ? 1.f : -1.f) + edge - blep(q, inc);
        if (offsetWidth != 0 && blendWeights[i][1] != 0) {
          float width = .5f + offsetWidth;
          float falling = p < width ? p + 1 - width : p - width;
          square =
              2 * ((p < width ? 1.f : 0.f) - width) + edge - blep(falling, inc);
        }
        float tri = 1 - 4 * std::abs(p - 0.5f) +
                    4 * inc * (blamp(p, inc) - blamp(q, inc));
        float late = p < duty ? p + (1 - duty) : p - duty;
        float pulse =
            2 * ((p < duty ? 1.f : 0.f) - duty) + edge - blep(late, inc);
        const auto &weights = blendWeights[i];
        float signal = weights[0] * saw + weights[1] * square +
                       weights[2] * tri + weights[3] * std::sin(tau * p) +
                       weights[4] * pulse;
        // Crossfade to a finite Fourier series with a lower crossover for
        // narrow pulses. Taper partials before Nyquist to avoid steps during
        // pitch bends.
        float step = inc * os;
        float start = pulseWidth < 0.2f ? 0.0125f : 0.025f;
        if (harmonicTop && step > start) {
          float blend = std::min(1.f, (step - start) * (2.5f / start));
          signal = std::lerp(
              signal, partialSum(p, step, tri, duty, weights, offsetWidth),
              blend);
        }
        // Zero-mean curvature on the ramp and asymmetry on the triangle.
        // Both corrections are periodic and keep the fundamental unchanged.
        const auto contour = [&](float phaseIn) {
          return color * (.045f * weights[0] * std::cos(2 * tau * phaseIn)
                        + .065f * weights[2] * std::sin(2 * tau * phaseIn));
        };
        const bool shapedWave = color != 0 && (weights[0] != 0 || weights[2] != 0);
        if (shapedWave)
          signal += contour(p);
        signal += syncResidual[i];
        syncResidual[i] = 0;
        if (i > 0 && hardSync[i - 1] && remainder >= 0) {
          double before = phase[i] + inc * (1 - remainder);
          float at = float(before - std::floor(before));
          // Distribute the fractional discontinuity over the two adjacent
          // oversamples. The regular oscillator already handles its own edges.
          float jump = -2 * at * weights[0] +
                       (at >= .5f + offsetWidth ? 2.f : 0.f) * weights[1] -
                       4 * std::min(at, 1 - at) * weights[2] -
                       std::sin(tau * at) * weights[3] +
                       (at >= duty ? 2.f : 0.f) * weights[4];
          if (shapedWave)
            jump += contour(0) - contour(at);
          float tail = float(remainder);
          signal += .5f * jump * tail * tail;
          syncResidual[i] = -.5f * jump * (1 - tail) * (1 - tail);
          phase[i] = inc * remainder;
        } else {
          remainder = -1;
          phase[i] += inc;
          if (phase[i] >= 1) {
            phase[i] -= 1;
            remainder = phase[i] / inc;
          }
        }
        current[i] = signal;
        oscTap[i] += signal / os;
      }
      // All modulators use the preceding oversample, so feedback is causal
      // regardless of oscillator order. Mixer inputs use the current sample.
      if (audioBus.active && os == 4)
        audioBus.raw[subFrame++] = current;
      previousOsc = current;
      for (int i = 0; i < 4; i++) {
        int src = sockets.mixer[i] ? socketBase + sockets.mixer[i] : mixerSource[i];
        float value = src == 0 ? current[i] : src == 7 ? 0.f : input(src);
        value = audioBus.feed(UtilityAudio::mixer1 + i, value);
        sum += value * level[i];
        colored += value * taperedLevel[i];
      }
      if(driveBlend>0) {
        float a=0, b=0;
        if(blend<1) {
          float x=sum*inputGain;
          a=symmetricDrive.process(x);
          if(driveBlend<1) a=std::lerp(std::tanh(x),a,driveBlend);
        }
        if(blend>0) {
          float x=.8f*colored*(inputGain/.34f);
          b=asymmetricDrive.process(x,currentCurve);
          if(driveBlend<1) b=std::lerp(MixerModel::shape(x,currentCurve),b,driveBlend);
        }
        return std::lerp(a,b,blend);
      }
      if (blend == 0)
        return std::tanh(sum * inputGain);
      float shaped = MixerModel::bus(colored, inputGain / .34f, currentCurve);
      if (blend == 1)
        return shaped;
      return std::lerp(std::tanh(sum * inputGain), shaped, blend);
    };
    auto pair = [&]() noexcept {
      float a = source();
      return sourceInner.down(a, source());
    };
    auto four = [&]() noexcept {
      float a = pair();
      return sourceMiddle.down(a, pair());
    };
    float x;
    if (os == 8) {
      float a = four();
      x = pulseWidth < 0.2f ? guard.down(a, four())
                            : sourceOuter.down(a, four());
    } else if (os == 4) {
      float a = pair();
      x = pulseWidth < 0.2f ? guard.down(a, pair())
                            : sourceOuter.down(a, pair());
    } else if (os == 2)
      x = pair();
    else
      x = source();
    float f =
        smooth(freq, cutoff) * std::exp2(shape * (smooth(amount, envAmount) +
                                                  6 * volts[CV::envAmount]) +
                                         motion.octaves);
    f *= std::exp2(
        smooth(trackOctaves,
               (trackingNote - 57) * std::clamp(tracking, 0.f, 1.f) / 12));
    float g = f;
    f *= std::exp2(smooth(space, spacing) + 3 * patch[7]);
    if (volts[CV::cut1])
      f *= std::exp2(5 * volts[CV::cut1]);
    if (volts[CV::cut2])
      g *= std::exp2(5 * volts[CV::cut2]);
    float r = std::clamp(smooth(peak, res) + patch[8], 0.f, 1.f);
    float r2 =
        std::clamp(smooth(peak2, res2 < 0 ? res : res2) + patch[9], 0.f, 1.f);
    // A high-pass state cannot be reused as a low-pass state. Fade from the
    // running pair to a fresh pair. Coalesce further switches during the fade.
    if (first)
      activeRoute = route;
    if (activeRoute != route && fadeRemaining == 0) {
      oldLeft = left;
      oldRight = right;
      previousRoute = activeRoute;
      activeRoute = route;
      left = {};
      right = {};
      fadeRemaining = fadeLength;
    }
    // A small excitation starts the resonant loop even with a silent mixer.
    smooth(boostMix, resonanceBoost ? 1.f : 0.f);
    if (std::abs(boostMix - float(resonanceBoost)) < .00005f)
      boostMix = float(resonanceBoost);
    const float excitation = 1.e-6f * (float(seed >> 8) / 8388608.f - 1);
    if (wideFilter && (r > .92f || r2 > .92f))
      x += excitation * (1.f - boostMix);
    // Excite the filter itself even if a silent patch breaks the mixer feed.
    const float seed1 = r > .79f ? boostMix * excitation : 0.f;
    const float seed2 = r2 > .79f ? boostMix * excitation : 0.f;
    float ceiling = rate * (wideFilter ? .46f : .44f);
    // Retain the four integrators and interpolate the nonlinear transfer
    // inside the feedback loop. Offline model 2 always uses full depth.
    smooth(stageMix,float(stageSaturation));
    if (std::abs(stageMix-float(stageSaturation)) < .00005f)
      stageMix=float(stageSaturation);
    const int model = candidate==1 && stageMix>0 ? 2 : candidate;
    const float depth = candidate==2 ? 1.f : stageMix;
    mixTap = x;
    float in1 = select(1, x);
    auto filtered = [&](Filter &filter1, Filter &filter2, int mode,
                        bool active, std::array<float,2> *taps = nullptr) {
      float a = filter1.tick(in1 + seed1, std::clamp(f, 20.f, ceiling), r, rate,
                             model, factor, mode != 2, wideFilter, boostMix, depth);
      float normal = mode == 0 ? a : x;
      float in2 = active ? select(2, normal, a)
                         : audioBus.feed(UtilityAudio::filter2,
                                         sockets.audio[2] == CV::filterReturn1 ? a
                                         : sockets.audio[2]                    ? lastJack[2]
                                         : jack[2] == 9 ? a : jack[2] ? lastJack[2] : normal);
      float b = filter2.tick(in2 + seed2, std::clamp(g, 20.f, ceiling), r2, rate,
                             model, factor, false, wideFilter, boostMix, depth);
      if (active)
        vcfTap = {a, b};
      if (taps)
        *taps = {a,b};
      if (mode == 0)
        a = b;
      // Identical oversampling on both branches gives matched FIR delay.
      if (mode == 1)
        a = b = (a + b) * 0.5f;
      return std::array<float, 2>{a, b};
    };
    auto [a, b] = filtered(left, right, activeRoute, true);
    if (fadeRemaining) {
      // The individual VCF outputs also feed patched VCAs, delay inputs,
      // host buses and the next frame's utility returns.
      std::array<float, 2> oldTaps{};
      auto old = filtered(oldLeft, oldRight, previousRoute, false, &oldTaps);
      float blend = float(fadeRemaining--) / fadeLength;
      for (int i = 0; i < 2; ++i)
        vcfTap[i] = std::lerp(vcfTap[i], oldTaps[i], blend);
      a = std::lerp(a, old[0], blend);
      b = std::lerp(b, old[1], blend);
    }
    // Keep both topologies running during a sweep. When a scene changes,
    // fade out its old path before assigning the second pair a new role.
    if ((otherRoute >= 0 && otherRoute != route) || routeMix > 0) {
      if (routeMix == 0 && parallelRoute != otherRoute) {
        parallelRoute = otherRoute;
        parallelLeft = {};
        parallelRight = {};
      }
      float target = parallelRoute == otherRoute && route != otherRoute ? routeAmount : 0.f;
      routeMix = first ? target : routeMix + std::clamp(target-routeMix,-1.f/fadeLength,1.f/fadeLength);
      std::array<float,2> taps{};
      auto second = filtered(parallelLeft, parallelRight, parallelRoute, false, &taps);
      a = std::lerp(a,second[0],routeMix);
      b = std::lerp(b,second[1],routeMix);
      for (int i=0;i<2;++i)
        vcfTap[i] = std::lerp(vcfTap[i],taps[i],routeMix);
    } else {
      parallelRoute = -1;
    }
    a = select(3, a, vcfTap[0], vcfTap[1]);
    b = select(4, b, vcfTap[0], vcfTap[1]);
    float split = smooth(splitMix, vcaMode == 1 ? 1.f : 0.f);
    float drone = smooth(droneMix, vcaMode == 2 ? 1.f : 0.f);
    std::array<float, 2> out{
        a * std::lerp(std::lerp(amplitude, shape, split), 1.f, drone),
        b * std::lerp(amplitude, 1.f, drone)};
    for (int i = 0; i < 2; i++) {
      int t = CV::vca1 + i;
      float atten = smooth(droneCV[i], cv.patched[t] ? 1.f : 0.f);
      float ctrl = volts[t];
      float normal = std::clamp(1.f + ctrl, 0.f, 2.f);
      float standalone = std::clamp(1.f - atten + ctrl, 0.f, 1.f);
      out[i] *= std::lerp(normal, standalone, drone);
    }
    std::array<float, 2> send{select(5, out[0], vcfTap[0], vcfTap[1]),
                              select(6, out[1], vcfTap[0], vcfTap[1])};
    float linked = patch[11] + volts[CV::feedback];
    float independent =
        smooth(separateFeedback, cv.patched[CV::feedback2] ? 1.f : 0.f);
    auto times = delayClock.tick(rate, external, timeMs, spacingMs,
                                 {volts[CV::time1], volts[CV::time2]},
                                 float(pulseClock.quarterMs(rate)));
    delayLine.process(
        out, delay + patch[10] + volts[CV::mix], feedback + linked, depthMs, 0,
        0, pingPong, &send, times,
        feedback + linked * (1 - independent) + volts[CV::feedback2],
        delayCircuit, delayClock.maximum());
    delayTap = delayLine.taps();
    audioBus.oscillator = oscTap;
    smooth(waveBlend, freeWaves ? 1.f : 0.f);
    if (std::abs(waveBlend - float(freeWaves)) < .00005f)
      waveBlend = float(freeWaves);
    for (auto &v : oscTap)
      v *= std::lerp(amplitude, 1.f, waveBlend);
    float gainOut = smooth(master, volume);
    // Preserve bias through saturation and the raw taps. Block it on the
    // listening path even with the symmetric mixer selected.
    const float rejectDC = std::max(blend, audioBus.coupling);
    for (int ch = 0; ch < 2; ch++) {
      // Keep the raw DC-coupled Mixer tap available for measurements.
      outputDC[ch] += tau * 7 * dt * (out[ch] - outputDC[ch]);
      if (rejectDC != 0)
        out[ch] -= rejectDC * outputDC[ch];
      preVolume[ch] = out[ch];
      out[ch] *= gainOut;
    }
    first = false;
    return out;
  }

private:
  static constexpr float tau = 2 * std::numbers::pi_v<float>;
  const float rate, dt, alpha;
  float pulseWidth;
  std::array<float, 41> pulseSin{}, pulseCos{};
  bool first = true;
  float smooth(float &state, float target) const noexcept {
    return state = first ? target : state + alpha * (target - state);
  }
  float partialSum(float phase01, float step, float tri, float duty,
                   const std::array<float, 5> &weights,
                   float pwm) const noexcept {
    float s = std::sin(tau * phase01), c = std::cos(tau * phase01);
    float sn = s, cn = c, y = weights[3] * s + weights[2] * tri;
    const bool moving = duty != pulseWidth && weights[4] != 0;
    float ds = moving ? std::sin(tau * duty) : 0.f,
          dc = moving ? std::cos(tau * duty) : 1.f;
    float sk = ds, ck = dc;
    for (int k = 1; k <= 40 && k * step < 0.49f; ++k) {
      float a = 2 / (tau * k);
      float term = -2 * a * weights[0] * sn;
      if (pwm != 0 && weights[1] != 0) {
        float angle = tau * k * (.5f + pwm);
        term += 2 * a * weights[1] *
                (std::sin(angle) * cn + (1 - std::cos(angle)) * sn);
      } else if (k % 2)
        term += 4 * a * weights[1] * sn;
      if (moving) {
        term += 2 * a * weights[4] * (sk * cn + (1 - ck) * sn);
        float next = sk * dc + ck * ds;
        ck = ck * dc - sk * ds;
        sk = next;
      } else
        term +=
            2 * a * weights[4] * (pulseSin[k] * cn + (1 - pulseCos[k]) * sn);
      y += term * std::clamp((0.49f - k * step) * 25, 0.f, 1.f);
      float next = sn * c + cn * s;
      cn = cn * c - sn * s;
      sn = next;
    }
    return y;
  }
  static float blep(float p, float h) noexcept {
    if (p < h) {
      float t = 1 - p / h;
      return -t * t;
    }
    if (p > 1 - h) {
      float t = 1 + (p - 1) / h;
      return t * t;
    }
    return 0;
  }
  static float blamp(float p, float h) noexcept {
    float d = std::min(p, 1 - p);
    if (d >= h)
      return 0;
    float t = 1 - d / h;
    return t * t * t / 3;
  }
  std::array<int, 128> notes{};
  int held = 0, voicesMode = 4, priority = 0;
  void erase(int midi) noexcept {
    for (int i = 0; i < held; ++i)
      if (notes[i] == midi) {
        for (int j = i + 1; j < held; ++j)
          notes[j - 1] = notes[j];
        --held;
        return;
      }
  }
  struct ReleaseFrame {
    bool valid = false;
    int tracking;
    std::array<int, 4> slots, tails, remaining, length, shape;
    std::array<float, 4> notes, current, from, step;
  } firstLift{};
  std::array<bool, 4> releasedVoices{};
  int allocation = 0, rotation = 0;
  std::array<int, 4> assigned{-1, -1, -1, -1};
  bool paired() const noexcept { return allocation >= 7 && voicesMode > 1; }
  // Keep sounding slots separate from the held-key stack. This prevents
  // a stolen pitch from returning when release restoration is disabled.
  void distribute(const std::array<int, 4> &keys, int n) noexcept {
    if (n == 0)
      assigned.fill(-1);
    else if (n == 1)
      assigned.fill(keys[0]);
    else if (n == 2)
      assigned = {keys[0], keys[0], keys[1], keys[1]};
    else if (n == 3)
      assigned = {keys[0], keys[0], keys[2], keys[1]};
    else
      assigned = keys;
  }
  std::array<int, 4> sounding(int &n) const noexcept {
    std::array<int, 4> keys{};
    n = 0;
    for (int i = 0; i < held && n < 4; i++) {
      if (std::find(assigned.begin(), assigned.end(), notes[i]) !=
          assigned.end())
        keys[n++] = notes[i];
    }
    return keys;
  }
  void pairPress(int midi) noexcept {
    if (held == 1) {
      assigned.fill(midi);
      return;
    }
    int n;
    auto keys = sounding(n);
    if (std::find(keys.begin(), keys.begin() + n, midi) != keys.begin() + n)
      return;
    if (n < voicesMode) {
      keys[n++] = midi;
      distribute(keys, n);
      return;
    }
    // At capacity replace the oldest still-sounding key in place.
    for (auto &slot : assigned)
      if (slot == keys[0])
        slot = midi;
  }
  void pairLift(int midi) noexcept {
    if (std::find(assigned.begin(), assigned.end(), midi) == assigned.end())
      return;
    int restore = -1;
    if (allocation >= 9)
      for (int i = held - 1; i >= 0; i--)
        if (std::find(assigned.begin(), assigned.end(), notes[i]) ==
            assigned.end()) {
          restore = notes[i];
          break;
        }
    for (int &slot : assigned)
      if (slot == midi)
        slot = restore;
    if (allocation == 8 || allocation == 10) {
      int n;
      auto keys = sounding(n);
      distribute(keys, n);
    }
  }
  void allocate(int midi) noexcept {
    for (int key : assigned)
      if (key == midi)
        return;
    int start = (allocation - 1) % 3 == 2 ? 0 : rotation;
    int index = -1;
    for (int i = 0; i < voicesMode; i++) {
      int candidate = (start + i) % voicesMode;
      if (assigned[candidate] < 0) {
        index = candidate;
        break;
      }
    }
    if (index < 0)
      for (int j = 0; j < held; j++) {
        auto it = std::find(assigned.begin(), assigned.end(), notes[j]);
        if (it != assigned.end()) {
          index = int(it - assigned.begin());
          break;
        }
      }
    if (index >= 0) {
      assigned[index] = midi;
      rotation = (index + 1) % voicesMode;
    }
  }
  void rebuildSlots() noexcept {
    rotation = 0;
    assigned.fill(-1);
    if (paired()) {
      std::array<int, 4> keys{};
      int n = std::min(held, voicesMode);
      std::copy_n(notes.begin() + held - n, n, keys.begin());
      distribute(keys, n);
      return;
    }
    if (allocation && voicesMode > 1)
      for (int j = 0; j < held; j++)
        allocate(notes[j]);
  }
  void assign(bool connected = true) noexcept {
    trackingNote = notes[held - 1];
    if (voicesMode == 1 && priority)
      for (int j = 0; j < held; ++j)
        trackingNote = priority == 1 ? std::min(trackingNote, notes[j])
                                     : std::max(trackingNote, notes[j]);
    int voices = std::min({held, voicesMode, std::clamp(count, 1, 4)});
    for (int i = 0; i < 4; ++i) {
      int slot = voicesMode == 2 && voices == 2 ? i / 2 : i % voices;
      if (!voiceActive(i))
        continue;
      float target = voicesMode == 1 ? trackingNote : allocation
                         ? assigned[voicesMode == 2 && !paired() ? i / 2 : i]
                         : notes[held - voices + slot];
      const float tuned = target + soundingTuning[int(target)];
      if (!played || target != pitch[i] || (!connected && legatoGlide)) {
        remainingGlide[i] = played && (!legatoGlide || connected)
                                ? int(rate * glideMs * .001f)
                                : 0;
        curve[i] = glideType;
        origin[i] = glidePitch[i];
        if (curve[i] == 1)
          remainingGlide[i] = int(std::round(remainingGlide[i] * std::abs(tuned - origin[i]) / 12.));
        duration[i] = remainingGlide[i];
        pitch[i] = target;
        if (!remainingGlide[i])
          glidePitch[i] = tuned;
      }
      if (amp.value == 0 && !remainingGlide[i] && vcaMode != 2)
        increment[i] = 440 * dt * std::exp2((tuned - 69) / 12);
    }
    played = true;
  }
  bool played = false;
  std::array<int, 4> remainingGlide{}, duration{}, curve{};
  std::array<float, 4> origin{};
  std::array<float, 4> glidePitch{69, 69, 69, 69};
  float splitMix = 0, droneMix = 0, master = 1;
  std::array<float, 4> pitch{69, 69, 69, 69}, increment{}, lfo{}, level{};
  std::array<std::array<float, 5>, 4> blendWeights{};
  std::array<float, 4> previousOsc{}, fmDC{}, fmAmount{}, widthAmount{};
  std::array<double, 4> phase{};
  std::array<float, 4> syncResidual{};
  std::uint32_t seed = 0x217ac45u;
  float freq = 0, peak = 0, pre = 0, amount = 0, space = 0, det = 0,
        driftAmount = 0, hiss = 0;
  // Final 2:1 low-pass for the narrow-duty experiment. A guard band
  // keeps mixer products away from Nyquist before nonlinear filtering.
  struct Guard {
    static constexpr int size = 95;
    float history[size]{}, coeff[size]{};
    int pos = 0;
    Guard() {
      double total = 0;
      for (int i = 0; i < size; ++i) {
        int d = i - size / 2;
        double w = 0.42 -
                   0.5 * std::cos(2 * std::numbers::pi * i / (size - 1)) +
                   0.08 * std::cos(4 * std::numbers::pi * i / (size - 1));
        coeff[i] = d ? float(w * std::sin(0.39 * std::numbers::pi * d) /
                             (std::numbers::pi * d))
                     : 0.39f;
        total += coeff[i];
      }
      for (auto &v : coeff)
        v /= total;
    }
    float down(float a, float b) noexcept {
      history[pos] = a;
      pos = (pos + 1) % size;
      history[pos] = b;
      pos = (pos + 1) % size;
      float y = 0;
      for (int i = 0; i < size; ++i)
        y += coeff[i] * history[(pos + i) % size];
      return y;
    }
  } guard;
  Decimator sourceInner, sourceMiddle, sourceOuter;
  Filter left{}, right{}, oldLeft{}, oldRight{};
  Filter parallelLeft{}, parallelRight{};
  float routeMix = 0;
  int parallelRoute = -1;
  const int fadeLength = std::max(1, int(rate * .006f));
  int activeRoute = 2, previousRoute = 2, fadeRemaining = 0;
  int trackingNote = 57;
  float trackOctaves = 0, peak2 = 0;
  StereoDelay delayLine;
};
