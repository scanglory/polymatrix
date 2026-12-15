#include "BassAnchor.h"
#include "Ember.h"
#include "MidiNoteOut.h"
#include "Tuning.h"
#include <thread>
#include "PatchPanel.h"
#include "SoundHelp.h"
using namespace juce;
#include "FactorySounds.h"
namespace {
using State = AudioProcessorValueTreeState;
constexpr const char *ids[] = {"cutoff", "res",     "space", "drive",
                               "attack", "release", "wet",   "feedback",
                               "wave",   "voices",  "ember"};
constexpr const char *names[] = {"Cutoff", "Resonance", "Spacing", "Drive",
                                 "Attack", "Release",   "Delay",   "Feedback",
                                 "Wave",   "Voice mode"};
const StringArray waves{"Saw", "Square", "Triangle", "Sine", "Pulse"},
    modes{"Mono", "Duo", "Four notes"};
String routeId(int k) {
  return "patch_" + String(k / 12) + "_" + String(k % 12);
}
const StringArray shapes{"Global",   "Saw",  "Square",
                         "Triangle", "Sine", "Pulse"};
const StringArray ranges{"32 ft", "16 ft", "8 ft", "4 ft", "2 ft"};
String osc(int i) { return "osc" + String(i + 1); }
struct Detail {
  const char *id, *label;
  float lo, hi, initial, skew;
};
constexpr Detail details[] = {
    {"filterAttack", "Filter attack", 2, 3000, 25, .25f},
    {"filterDecay", "Filter decay", 2, 5000, 350, .3f},
    {"filterSustain", "Filter sustain", 0, 1, .25f, 1},
    {"filterRelease", "Filter release", 2, 5000, 200, .3f},
    {"envDepth", "Filter amount", -6, 6, 0, 1},
    {"attack", "Amp attack", 2, 3000, 8, .25f},
    {"ampDecay", "Amp decay", 2, 5000, 150, .3f},
    {"ampSustain", "Amp sustain", 0, 1, .76f, 1},
    {"release", "Amp release", 2, 5000, 180, .3f},
    {"noise", "Noise", 0, 1, 0, 1}};
struct Mode {
  String id, name;
  StringArray items;
  int initial;
};
#include "ArpPanel.h"
#include "CVPanel.h"
#include "AudioPanel.h"
#include "FlowPanel.h"
#include "MixPanel.h"
#include "ModPanel.h"
#include "Rack.h"
#include "RackPanel.h"
const char *const syncIds[] = {"syncEnable", "sync12", "sync23", "sync34"};
const char *const syncLabels[] = {"Hard sync", "Sync 1 to 2", "Sync 2 to 3",
                                  "Sync 3 to 4"};
State::ParameterLayout parameters() {
  State::ParameterLayout result;
  auto add = [&](int i, float lo, float hi, float v, float skew = 1.f) {
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{ids[i], 1}, names[i],
        NormalisableRange<float>(lo, hi, 0, skew), v));
  };
  add(0, 40, 18000, 2000, .3f);
  add(1, 0, 1, .3f);
  add(2, -3, 3, .35f);
  add(3, .1f, 8, 1, .5f);
  add(4, 2, 3000, 8, .25f);
  add(5, 2, 5000, 180, .3f);
  add(6, 0, 1, 0);
  add(7, 0, .92f, .45f);
  result.add(std::make_unique<AudioParameterChoice>(ParameterID{ids[8], 1},
                                                    names[8], waves, 0));
  result.add(std::make_unique<AudioParameterChoice>(ParameterID{ids[9], 1},
                                                    names[9], modes, 2));
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"ember", 1},
                                                  "Ember", false));
  for (int k = 0; k < 72; ++k) {
    String title = String(Matrix::sources[k / 12].data()) + " to " +
                   String(Matrix::targets[k % 12].data());
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{routeId(k), 2}, title, NormalisableRange<float>(-1, 1),
        0.f));
  }
  for (int i = 0; i < 4; ++i) {
    String title = "Osc " + String(i + 1);
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{osc(i) + "Shape", 3}, title + " waveform", shapes, 0));
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{osc(i) + "Range", 3}, title + " range", ranges, 2));
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{osc(i) + "Tune", 3}, title + " tune",
        NormalisableRange<float>(-1200, 1200, 1), 0));
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{osc(i) + "Level", 3}, title + " level", 0.f, 1.f, 1.f));
  }
  for (auto &d : details)
    if (String(d.id) != "attack" && String(d.id) != "release")
      result.add(std::make_unique<AudioParameterFloat>(
          ParameterID{d.id, 3}, d.label,
          NormalisableRange<float>(d.lo, d.hi, 0, d.skew), d.initial));
  for (auto &d : flowDials)
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{d.id, 4}, d.label,
        NormalisableRange<float>(d.lo, d.hi, 0, d.skew), d.initial));
  for (auto &m : flowMenus)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{m.id, 4}, m.name, m.items, m.initial));
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"legatoGlide", 4},
                                                  "Legato glide", false));
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"extended", 4},
                                                  "10 s envelopes", false));
  for (int i = 0; i < 4; i++)
    result.add(std::make_unique<AudioParameterBool>(ParameterID{syncIds[i], 5},
                                                    syncLabels[i], false));
  for (auto &d : modDials)
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{d.id, 6}, d.label,
        NormalisableRange<float>(d.lo, d.hi, 0, d.skew), d.initial));
  for (auto &m : modMenus)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{m.id, 6}, m.name, m.items, m.initial));
  for (auto &m : arpMenus)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{m.id, 7}, m.name, m.items, m.initial));
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"arpOn", 7},
                                                  "Arpeggiator", false));
  result.add(std::make_unique<AudioParameterFloat>(
      ParameterID{"arpRate", 7}, "Arp rate", .25f, 30.f, 8.f));
  result.add(std::make_unique<AudioParameterFloat>(
      ParameterID{"arpGate", 7}, "Arp gate", 5.f, 99.f, 60.f));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"sequence", 7}, "Pattern", patternNames(), 0));
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 6; j++) {
      auto id = ParameterID{osc(i) + audioSuffix[j], 8};
      auto label = "Osc " + String(i + 1) + audioLabels[j];
      if (j < 3)
        result.add(std::make_unique<AudioParameterChoice>(id, label,
                                                          j == 0 ? mixChoices
                                                          : j == 1
                                                              ? fmChoices
                                                              : gainChoices,
                                                          0));
      else {
        float limit = j == 3 ? 2000.f : j == 4 ? .45f : 1.f;
        result.add(std::make_unique<AudioParameterFloat>(id, label, -limit,
                                                         limit, 0.f));
      }
    }
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"wide", 8},
                                                  "Wide filter", false));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"allocation", 8}, "Voice allocation", polyModes, 1));
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"fxOn", 9},
                                                  "Rack on", false));
  for (auto d : fxDials)
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{d.id, 9}, d.label,
        NormalisableRange<float>(d.lo, d.hi, 0, d.skew), d.initial));
  for (int i = 0; i < 7; i++)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{jackId(i), 9}, jackNames[i], jackOptions(i), 0));
  for (int i = 0; i < 14; i++) {
    auto id = ParameterID{cvId(i), 10};
    if (i >= 2 && (i - 2) % 4 == 3)
      result.add(
          std::make_unique<AudioParameterFloat>(id, cvName(i), -1.f, 1.f, 0.f));
    else
      result.add(std::make_unique<AudioParameterChoice>(id, cvName(i),
                                                        cvOptions(i), 0));
  }
  for (auto d : mixDials)
    result.add(std::make_unique<AudioParameterFloat>(
        ParameterID{d.id, 11}, d.label,
        NormalisableRange<float>(d.lo, d.hi,
                                 d.hi == 24 || d.hi == 12000 ? 1.f
                                 : d.hi == 1                 ? .001f
                                                             : .1f,
                                 d.skew),
        d.initial));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"mixerCurve", 11}, "Mixer curve",
      StringArray{"Symmetric", "Asymmetric"}, 0));
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"syncExpand", 11},
                                                  "Expand sync range", false));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"unison", 12}, "Paraphonic unison", unisonOptions, 0));
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"arpHold", 13},
                                                  "Hold keys", false));
  result.add(std::make_unique<AudioParameterBool>(ParameterID{"repeatEnds", 13},
                                                  "Repeat ends", true));
  result.add(std::make_unique<AudioParameterFloat>(
      ParameterID{"swing", 13}, "Swing", NormalisableRange<float>(22, 78, 2),
      50));
  result.add(std::make_unique<AudioParameterFloat>(
      ParameterID{"tapBpm", 13}, "Tapped tempo",
      NormalisableRange<float>(0, 300, .1f), 0));
  result.add(std::make_unique<AudioParameterFloat>(
      ParameterID{"gateHold", 13}, "Mixer gate hold",
      NormalisableRange<float>(0, 125, 1), 0));
  for (auto &opt : delayOptions)
    result.add(std::make_unique<AudioParameterChoice>(ParameterID{opt.id, 14},
                                                      opt.name, opt.items, 0));
  for (int i = 0; i < 16; i++) {
    ParameterID id{signalId(i), 15};
    if (i >= 4 && i % 4 == 3)
      result.add(std::make_unique<AudioParameterFloat>(id, signalName(i), -1.f,
                                                       1.f, 0.f));
    else
      result.add(std::make_unique<AudioParameterChoice>(id, signalName(i),
                                                        signalOptions(i), 0));
  }
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"offsetPulses", 16}, "Offset square and pulse", false));
  for (int i = 0; i < 4; i++)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{osc(i) + "PWMSource", 16},
        "Osc " + String(i + 1) + " PWM source", pwmChoices, 0));
  result.add(std::make_unique<AudioParameterFloat>(
      ParameterID{"toneAB", 17}, "Tone A to B", 0.f, 100.f, 0.f));
  for (int i = 0; i < 6; ++i)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{utilityAudioId(i), 18}, utilityAudioName(i),
        utilityAudioChoices, 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"utilityOversampling", 19}, "Utility oversampling", true));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"fxAnchor", 20}, "Bass anchor", anchorOptions(), 0));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"monoPriority", 21}, "Mono priority", priorityModes, 0));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"glideType", 21}, "Glide type", glideModes, 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"gatedGlide", 21}, "Gated glide", false));
  for (int i = 0; i < 12; i++)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{returnId(i), 22}, returnName(i), returnChoices, 0));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"clockPPQN", 23}, "Clock input pulses", pulseOptionsList(), 0));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"seqKeys", 24}, "Sequence keyboard", keyModes, 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"arpCVOnly", 24}, "Pattern CV only", false));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"linkCutoff", 25}, "Link cutoff CV", true));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"bendRange", 26}, "Pitch bend range", bendChoices(), 2));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"positiveSquare", 26}, "Unipolar square", false));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"extendAux", 26}, "Extend aux CV", true));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"filterNoiseOut", 26}, "Filter noise out", true));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"resumeKeys", 27}, "Resume sequence", false));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"queueChanges", 27}, "Queue sequence changes", false));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"avoidRepeats", 27}, "Avoid random repeats", false));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"cvMirror", 28}, "CV mirroring", mirrorChoices, Engine::separateCV));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"inputChannel", 28}, "MIDI input channel", midiChannels(), 0));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"outputPPQN", 29}, "Clock output pulses", outputRates(), 3));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"clockAlways", 29}, "Always send clock", false));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"keyGrid", 29}, "Lock keys to grid", false));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"sendChannel", 30}, "MIDI output channel", sendChannels(), 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"sendKeys", 30}, "Send keys", false));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"sendPattern", 30}, "Send arp / seq", false));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"velocityCurve", 31}, "Velocity curve", velocityCurves, 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"sendWheels", 31}, "Send wheels", false));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"receiveProgram", 32}, "Receive program changes", true));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"sendProgram", 32}, "Send program changes", false));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"tuningTable", 33}, "Tuning table", tuningNames(), 0));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"sendPanel", 34}, "Panel CC output", sendPanelModes, 0));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"readPanel", 34}, "Panel CC input", readPanelModes, 0));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"midiClockIn", 35}, "MIDI clock input", midiClockInModes, 0));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"midiClockOut", 35}, "MIDI clock output", midiClockOutModes, 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"releaseChord", 36}, "Release chord", true));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"mixerDC", 37}, "Mixer DC coupling", false));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"freeWaves", 38}, "Free wave outputs", false));
  for (int j = 0; j < 8; ++j)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{waveRowId(j), 38}, "Osc " + String(j/2+1) +
        (j%2 ? " PWM utility" : " FM utility"), waveRows, 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"resonanceBoost", 39}, "Resonance boost", false));
  result.add(std::make_unique<AudioParameterFloat>(
      ParameterID{"mixerTaper", 40}, "Mixer taper",
      NormalisableRange<float>(1.f, 4.f, .01f), 3.f));
  for (int i = 0; i < 8; ++i)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{multId(i), 41}, multName(i), multChoices(), 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"delayTapActive", 42}, "Independent delay tap", false));
  result.add(std::make_unique<AudioParameterFloat>(
      ParameterID{"delayBpm", 42}, "Delay tempo", NormalisableRange<float>(30, 300, .1f), 120));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"longDelay", 42}, "Long delay", false));
  result.add(std::make_unique<AudioParameterChoice>(
      ParameterID{"bucketLine", 43}, "Bucket delay",
      StringArray{"Off", "BBD bright", "BBD dark"}, 0));
  result.add(std::make_unique<AudioParameterFloat>(
      ParameterID{"mixNegative", 44}, "Mixer negative limit",
      NormalisableRange<float>(.15f, 1.20f, .001f), MixerModel::original.negative));
  result.add(std::make_unique<AudioParameterFloat>(
      ParameterID{"mixPositive", 44}, "Mixer positive limit",
      NormalisableRange<float>(.15f, 1.20f, .001f), MixerModel::original.positive));
  result.add(std::make_unique<AudioParameterFloat>(
      ParameterID{"mixKnee", 44}, "Mixer knee",
      NormalisableRange<float>(.25f, .95f, .001f), MixerModel::original.knee));
  for (int i = 0; i < 5; ++i)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{clockRowId(i), 45}, (i == 4 ? String("Delay sync") : signalName(i)) + " utility",
        waveRows, 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"deepTone", 46}, "Deep Tone", false));
  // Preserve the old normalized values of both original trigger choices.
  for (int i = 0; i < 2; ++i)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{triggerRouteId(i), 47}, cvName(i) + " route", triggerRoutes, 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"morphMixer", 48}, "Morph mixer", false));
  for (int i = 0; i < 12; ++i)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{linkId(i), 49}, linkName(i), linkOptions(i), 0));
  // Preserve the normalized positions of all 35 original mult choices.
  for (int i = 0; i < 8; ++i)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{multWaveId(i), 50}, "Mult " + String(i/4+1) + " jack " +
        String(i%4+1) + " oscillator", multWaveChoices, 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"hqDrive",51},"HQ drive",false));
  for(int i=0;i<8;++i)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{multGateId(i),52}, "Mult " + String(i/4+1) + " jack " +
        String(i%4+1) + " trigger", multGateChoices, 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"organicDrift",53},"Organic drift",false));
  for(int i=0;i<8;++i)
    result.add(std::make_unique<AudioParameterChoice>(
        ParameterID{multTimingId(i),54}, "Mult " + String(i/4+1) + " jack " +
        String(i%4+1) + " timing", multTimingChoices, 0));
  result.add(std::make_unique<AudioParameterBool>(
      ParameterID{"stageSaturation",55},"Interstage saturation",false));
  return result;
}
#include "MidiSync.h"
#include "PanelCC.h"
#include "TonePair.h"
class Instrument final : public AudioProcessor {
public:
  bool colourPanels = false; // Per editor instance, independent of preset state.
  std::atomic<unsigned> stateGeneration{0};
  State state{*this, nullptr, "Bentriarch", parameters()};
  std::atomic<float> *delayTapActive = state.getRawParameterValue("delayTapActive");
  std::atomic<float> *delayBpm = state.getRawParameterValue("delayBpm");
  std::atomic<float> *bucketLine = state.getRawParameterValue("bucketLine");
  std::atomic<float> *longDelay = state.getRawParameterValue("longDelay");
  std::atomic<float> *releaseChord = state.getRawParameterValue("releaseChord");
  std::atomic<float> *mixNegative = state.getRawParameterValue("mixNegative");
  std::atomic<float> *mixPositive = state.getRawParameterValue("mixPositive");
  std::atomic<float> *mixKnee = state.getRawParameterValue("mixKnee");
  std::atomic<float> *mixerTaper = state.getRawParameterValue("mixerTaper");
  std::atomic<float> *organicDrift = state.getRawParameterValue("organicDrift");
  std::atomic<float> *hqDrive = state.getRawParameterValue("hqDrive");
  std::atomic<float> *mixerDC = state.getRawParameterValue("mixerDC");
  std::atomic<float> *freeWaves = state.getRawParameterValue("freeWaves");
  std::array<std::atomic<float> *,8> waveRowsIn{};
  std::array<std::atomic<float> *,5> clockRows{};
  std::array<std::atomic<float> *,2> triggerRoutesIn{};
  std::atomic<float> *stageSaturation = state.getRawParameterValue("stageSaturation");
  std::atomic<float> *resonanceBoost = state.getRawParameterValue("resonanceBoost");
  MidiSync syncPorts{state};
  double echoFlash = 0, tapFlash = 0;
  float lastDelayTempo = 0;
  std::atomic<bool> hasHostTempo{false};
  double clockRate = 48000;
  bool localRun = false;
  PanelCC panelCC{state};
  TonePair pair;
  std::atomic<float> *outputPPQN = state.getRawParameterValue("outputPPQN");
  std::atomic<float> *clockAlways = state.getRawParameterValue("clockAlways");
  std::atomic<float> *keyGrid = state.getRawParameterValue("keyGrid");
  std::atomic<float> *mirror = state.getRawParameterValue("cvMirror");
  std::atomic<float> *inputChannel = state.getRawParameterValue("inputChannel");
  int listening = 0;
  std::atomic<float> *resumeKeys = state.getRawParameterValue("resumeKeys");
  std::atomic<float> *queueChanges = state.getRawParameterValue("queueChanges");
  std::atomic<float> *avoidRepeats = state.getRawParameterValue("avoidRepeats");
  std::atomic<float> *seqKeys = state.getRawParameterValue("seqKeys");
  std::atomic<float> *arpCVOnly = state.getRawParameterValue("arpCVOnly");
  std::atomic<float> *bendRange = state.getRawParameterValue("bendRange");
  std::atomic<float> *positiveSquare = state.getRawParameterValue("positiveSquare");
  std::atomic<float> *extendAux = state.getRawParameterValue("extendAux");
  std::atomic<float> *filterNoiseOut = state.getRawParameterValue("filterNoiseOut");
  std::atomic<float> *linkCutoff = state.getRawParameterValue("linkCutoff");
  std::atomic<float> *clockPPQN = state.getRawParameterValue("clockPPQN");
  std::atomic<float> *oversampling =
      state.getRawParameterValue("utilityOversampling");
  std::atomic<float> *morphMixer = state.getRawParameterValue("morphMixer");
  std::atomic<float> *deepTone = state.getRawParameterValue("deepTone");
  std::atomic<float> *tone = state.getRawParameterValue("toneAB");
  std::array<std::atomic<float> *, 11> p{};
  std::array<std::atomic<float> *, 72> cables{};
  std::array<std::array<std::atomic<float> *, 4>, 4> bank{};
  std::array<std::atomic<float> *, 10> env{};
  std::array<std::atomic<float> *, 9> dial{};
  std::array<std::atomic<float> *, 6> mode{};
  std::array<std::atomic<float> *, 4> syncParams{};
  std::array<std::atomic<float> *, 9> md{};
  std::array<std::atomic<float> *, 5> mm{};
  std::atomic<float> *priority = state.getRawParameterValue("monoPriority");
  std::atomic<float> *curve = state.getRawParameterValue("glideType");
  std::atomic<float> *gated = state.getRawParameterValue("gatedGlide");
  std::atomic<float> *legato = nullptr;
  std::atomic<float> *extended = nullptr;
  std::array<std::atomic<float> *, 11> ar{};
  std::array<std::array<std::atomic<float> *, 6>, 4> audioRoute{};
  SequenceBank sequences;
  std::atomic<float> *unison = nullptr;
  std::atomic<float> *allocation = nullptr;
  std::atomic<float> *wide = nullptr;
  std::atomic<float> *pattern = nullptr;
  std::atomic<int> arpNote{-1};
  bool clockPatched() {
    return signals[1]->load() > 0 || clockRows[1]->load() > 0 ||
           state.getRawParameterValue("midiClockIn")->load() > 0;
  }
  std::atomic<float> arpHz{8};
  std::array<std::atomic<float> *, 4> echo{};
  std::atomic<unsigned> panelLights{0};
  std::atomic<int> clockMs{0}, leftMs{0};
  std::unique_ptr<Engine> engine;
  std::unique_ptr<Rack> rack;
  std::array<std::atomic<float> *, 16> fx{};
  std::array<std::atomic<float> *, 7> jacks{};
  std::array<std::atomic<float> *, 16> signals{};
  std::array<std::atomic<float> *, 8> sockets{}, multWaves{}, multGates{}, multTimings{};
  std::array<std::atomic<float> *, 6> utilityAudio{};
  std::array<std::atomic<float> *, 12> returns{}, utilityLinks{};
  std::array<std::atomic<float> *, 14> utilities{};
  std::array<std::atomic<float> *, 7> mix{};
  std::array<std::atomic<float> *, 5> pulseOptions{};
  std::atomic<float> *fxOn = nullptr;
  std::atomic<float> *anchor = state.getRawParameterValue("fxAnchor");
  MidiNoteOut output;
  TuningBank tunings;
  auto selectedTable() const { return int(tableIndex->load()); }
  std::atomic<float> *tableIndex = state.getRawParameterValue("tuningTable");
  RangedAudioParameter *tableParam = state.getParameter("tuningTable");
  std::atomic<float> *receiveProgram = state.getRawParameterValue("receiveProgram"),
                     *sendProgram = state.getRawParameterValue("sendProgram");
  std::atomic<int> incomingSlot{-1};
  int lastSelection = 0, waitingProgram = -1;
  unsigned seenState = 0;
  std::atomic<float> *sendChannel = state.getRawParameterValue("sendChannel"),
                     *sendKeys = state.getRawParameterValue("sendKeys"),
                     *velocityCurve = state.getRawParameterValue("velocityCurve"),
                     *sendWheels = state.getRawParameterValue("sendWheels"),
                     *sendPattern = state.getRawParameterValue("sendPattern");
  MidiBridge bridge;
  std::atomic<int> meter{0};
  Instrument()
      : AudioProcessor(
            BusesProperties()
                .withInput("External", AudioChannelSet::stereo(), false)
                .withOutput("Stereo", AudioChannelSet::stereo(), true)
                .withOutput("Osc 1 + 2", AudioChannelSet::stereo(), false)
                .withOutput("Osc 3 + 4", AudioChannelSet::stereo(), false)
                .withOutput("Delay", AudioChannelSet::stereo(), false)
                .withOutput("VCF 1 + 2", AudioChannelSet::stereo(), false)
                .withOutput("Mixer", AudioChannelSet::stereo(), false)
                .withOutput("Pre-volume", AudioChannelSet::stereo(), false)
                .withOutput("Clock Out", AudioChannelSet::stereo(), false)) {
    jassert(multChoices().size() == ControlVoltage::audioBase + UtilityAudio::count);
    static_assert(ControlVoltage::waveBase == ControlVoltage::audioBase + UtilityAudio::count - 1);
    for (int i = 0; i < 8; ++i) {
      sockets[i] = state.getRawParameterValue(multId(i));
      multTimings[i] = state.getRawParameterValue(multTimingId(i));
      multGates[i] = state.getRawParameterValue(multGateId(i));
      multWaves[i] = state.getRawParameterValue(multWaveId(i));
    }
    jassert(utilityAudioChoices.size() == UtilityAudio::count);
    jassert(returnChoices.size() == ControlVoltage::clockPulse -
                                        ControlVoltage::mixerReturn + 1);
    for (int i = 0; i < 12; ++i) {
      returns[i] = state.getRawParameterValue(returnId(i));
      utilityLinks[i] = state.getRawParameterValue(linkId(i));
    }
    for (int i = 0; i < 6; ++i)
      utilityAudio[i] = state.getRawParameterValue(utilityAudioId(i));
    for (int j = 0; j < 8; ++j)
      waveRowsIn[j] = state.getRawParameterValue(waveRowId(j));
    for (int i = 0; i < 5; ++i)
      clockRows[i] = state.getRawParameterValue(clockRowId(i));
    for (int i = 0; i < 2; ++i)
      triggerRoutesIn[i] = state.getRawParameterValue(triggerRouteId(i));
    pulseOptions[0] = state.getRawParameterValue("offsetPulses");
    for (int i = 0; i < 4; i++)
      pulseOptions[1 + i] = state.getRawParameterValue(osc(i) + "PWMSource");
    for (int i = 0; i < 16; i++)
      fx[i] = state.getRawParameterValue(fxDials[i].id);
    for (int i = 0; i < 7; i++)
      jacks[i] = state.getRawParameterValue(jackId(i));
    for (int i = 0; i < 14; i++)
      utilities[i] = state.getRawParameterValue(cvId(i));
    for (int i = 0; i < 16; i++)
      signals[i] = state.getRawParameterValue(signalId(i));
    for (int i = 0; i < 5; i++)
      mix[i] = state.getRawParameterValue(mixDials[i].id);
    mix[5] = state.getRawParameterValue("mixerCurve");
    mix[6] = state.getRawParameterValue("syncExpand");
    fxOn = state.getRawParameterValue("fxOn");
    for (int i = 0; i < 9; i++)
      dial[i] = state.getRawParameterValue(flowDials[i].id);
    for (int i = 0; i < 6; i++)
      mode[i] = state.getRawParameterValue(flowMenus[i].id);
    for (int i = 0; i < 4; i++)
      syncParams[i] = state.getRawParameterValue(syncIds[i]);
    for (int i = 0; i < 9; i++)
      md[i] = state.getRawParameterValue(modDials[i].id);
    for (int i = 0; i < 5; i++)
      mm[i] = state.getRawParameterValue(modMenus[i].id);
    for (int i = 0; i < 3; i++)
      ar[i] = state.getRawParameterValue(arpMenus[i].id);
    for (int i = 0; i < 4; i++)
      echo[i] = state.getRawParameterValue(delayOptions[i].id);
    ar[3] = state.getRawParameterValue("arpOn");
    ar[4] = state.getRawParameterValue("arpRate");
    ar[5] = state.getRawParameterValue("arpGate");
    ar[6] = state.getRawParameterValue("arpHold");
    ar[7] = state.getRawParameterValue("repeatEnds");
    ar[8] = state.getRawParameterValue("swing");
    ar[9] = state.getRawParameterValue("tapBpm");
    ar[10] = state.getRawParameterValue("gateHold");
    pattern = state.getRawParameterValue("sequence");
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 6; j++)
        audioRoute[i][j] = state.getRawParameterValue(osc(i) + audioSuffix[j]);
    wide = state.getRawParameterValue("wide");
    unison = state.getRawParameterValue("unison");
    allocation = state.getRawParameterValue("allocation");
    extended = state.getRawParameterValue("extended");
    legato = state.getRawParameterValue("legatoGlide");
    for (int i = 0; i < 4; ++i) {
      int j = 0;
      for (auto suffix : {"Shape", "Range", "Tune", "Level"})
        bank[i][j++] = state.getRawParameterValue(osc(i) + suffix);
    }
    for (int i = 0; i < 10; ++i)
      env[i] = state.getRawParameterValue(details[i].id);
    for (size_t i = 0; i < p.size(); ++i)
      p[i] = state.getRawParameterValue(ids[i]);
    for (int k = 0; k < 72; ++k)
      cables[k] = state.getRawParameterValue(routeId(k));
  }
  const String getName() const override { return "Bentriarch"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return true; }
  double getTailLengthSeconds() const override { return 36; }
  // Programs 1..12 select the saved slots. The host-only final entry
  // represents the arpeggiator, so a first switch to slot 1 is observable.
  int getNumPrograms() override { return 13; }
  int getCurrentProgram() override {
    const int selected = int(pattern->load());
    return selected ? selected - 1 : 12;
  }
  void setCurrentProgram(int index) override {
    if (index < 0 || index > 12 || receiveProgram->load() < .5f ||
        sequences.recording.load() >= 0 ||
        (index < 12 && !sequences.slots[index].length.load()))
      return;
    const int selected = index == 12 ? 0 : index + 1;
    if (int(pattern->load()) == selected)
      return;
    incomingSlot.store(selected);
    auto *param = state.getParameter("sequence");
    param->setValueNotifyingHost(param->convertTo0to1(float(selected)));
  }
  const String getProgramName(int index) override {
    return index == 12 ? String("Arpeggio") : "Sequence " + String(index + 1);
  }
  void changeProgramName(int, const String &) override {}
  bool hasEditor() const override { return true; }
  AudioProcessorEditor *createEditor() override;
  bool isBusesLayoutSupported(const BusesLayout &l) const override {
    auto valid = [](const auto &set) {
      return set.isDisabled() || set == AudioChannelSet::stereo();
    };
    for (auto &set : l.outputBuses)
      if (!valid(set))
        return false;
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo() &&
           valid(l.getMainInputChannelSet());
  }
  void prepareToPlay(double rate, int) override {
    rack = std::make_unique<Rack>(rate);
    engine = std::make_unique<Engine>(rate, .155f);
    engine->amp.curved = engine->contour.curved = true;
    engine->candidate = 1;
    engine->factor = 4;
    engine->arp.bank = &sequences;
    clockRate = rate;
    echoFlash = tapFlash = 0;
    lastDelayTempo = 0;
    hasHostTempo.store(false);
    panelLights.store(0);
    syncPorts.transport = -1;
    listening = int(inputChannel->load());
    bridge.sink = nullptr;
    bridge.release(*engine);
    lastSelection = int(pattern->load());
    seenState = stateGeneration.load();
    waitingProgram = -1;
    incomingSlot.store(-1);
    panelCC.reset();
    tunings.reset();
    output.restarting = true;
    output.events.ensureSize(2048 * 9);
    bridge.sink = &output;
  }
  void releaseResources() override {
    syncPorts.release();
    engine.reset();
    rack.reset();
  }
  void getStateInformation(MemoryBlock &data) override {
    auto saved = state.copyState();
    for (int i = 0; i <= TuningBank::slots; ++i) {
      auto &t = i ? tunings.table[i] : tunings.overlay;
      TuningBank::Scale values;
      unsigned version;
      while (!t.read(values, version))
        std::this_thread::yield();
      auto key = "scale" + String(i);
      saved.removeProperty(key, nullptr);
      if (values != TuningBank::Scale{})
        saved.setProperty(
            key, MemoryBlock(values.data(), sizeof(values)).toBase64Encoding(),
            nullptr);
    }
    if (auto other = pair.snapshot(); other.isValid())
      saved.appendChild(other, nullptr);
    for (int i = 0; i < 12; i++) {
      auto &slot = sequences.slots[i];
      StringArray words;
      int n = slot.length.load();
      for (int j = 0; j < n; j++)
        words.add(String::toHexString(int64(slot.data[j].load())));
      saved.setProperty("seq" + String(i), words.joinIntoString(" "), nullptr);
    }
    if (auto xml = saved.createXml())
      copyXmlToBinary(*xml, data);
  }
  void setStateInformation(const void *data, int size) override {
    if (auto xml = getXmlFromBinary(data, size))
      if (xml->hasTagName(state.state.getType())) {
        auto tree = ValueTree::fromXml(*xml);
        // Only 0.25 patches with connected audio branches need the old
        // multiplier.
        auto other = tree.getChildWithName("Comparison");
        // Previous projects keep independent cutoff jacks (through 0.32),
        // raw noise taps and the original auxiliary CV limit (through 0.33).
        // Through 0.35 keyboard CV followed the engine's sounding notes.
        // Loading a pre-0.38 preset must also close both MIDI sends.
        for (String id : {"linkCutoff", "filterNoiseOut", "extendAux", "cvMirror",
                          "sendChannel", "sendKeys", "sendPattern", "velocityCurve",
                          "sendWheels", "sendProgram", "tuningTable",
                          "sendPanel", "readPanel", "midiClockIn", "midiClockOut",
                          "releaseChord", "mixerDC", "allocation"}) {
          if (!tree.getChildWithProperty("id", id).isValid())
            tree.appendChild(ValueTree("PARAM", {{"id", id}, {"value", 0.f}}),
                             nullptr);
          if (other.isValid() && !other.hasProperty(id))
            other.setProperty(id, 0.f, nullptr);
        }
        if (!tree.getChildWithProperty("id", "receiveProgram").isValid())
          tree.appendChild(ValueTree("PARAM", {{"id", "receiveProgram"},
                                                {"value", 1.f}}), nullptr);
        if (other.isValid() && !other.hasProperty("receiveProgram"))
          other.setProperty("receiveProgram", 1.f, nullptr);
        for (int i = 0; i < 6; ++i) {
          auto id = utilityAudioId(i);
          if (!tree.getChildWithProperty("id", "utilityOversampling")
                   .isValid() &&
              float(tree.getChildWithProperty("id", id).getProperty("value",
                                                                    0)) > 0)
            tree.appendChild(ValueTree("PARAM", {{"id", "utilityOversampling"},
                                                 {"value", 0.f}}),
                             nullptr);
          if (other.isValid() && !other.hasProperty("utilityOversampling") &&
              float(other.getProperty(id, 0)) > 0)
            other.setProperty("utilityOversampling", 0.f, nullptr);
        }
        // Older state chunks omit new controls. Never inherit a previous Drone.
        for (auto *param : getParameters()) {
          if (auto *v = dynamic_cast<RangedAudioParameter *>(param);
              v && !tree.getChildWithProperty("id", v->paramID).isValid())
            tree.appendChild(
                ValueTree("PARAM", {{"id", v->paramID},
                                    {"value", v->convertFrom0to1(
                                                  v->getDefaultValue())}}),
                nullptr);
        }
        for (int i = 0; i <= TuningBank::slots; ++i) {
          auto key = "scale" + String(i);
          MemoryBlock data;
          TuningBank::Scale values{};
          if (tree.hasProperty(key) &&
              data.fromBase64Encoding(tree.getProperty(key).toString()) &&
              data.getSize() == sizeof(values)) {
            std::memcpy(values.data(), data.getData(), sizeof(values));
            for (auto &v : values)
              if (!std::isfinite(v) || std::abs(v) > 128)
                v = 0;
          }
          tree.removeProperty(key, nullptr);
          auto &t = i ? tunings.table[i] : tunings.overlay;
          while (!t.publish(values, t.generation.load()))
            std::this_thread::yield();
        }
        sequences.tieNext.store(-1);
        sequences.recording.store(-1);
        for (int i = 0; i < 12; i++) {
          auto &slot = sequences.slots[i];
          auto words = StringArray::fromTokens(
              tree.getProperty("seq" + String(i)).toString(), " ", "");
          int n = std::min(256, words.size());
          for (int j = 0; j < n; j++)
            slot.data[j].store(uint64_t(words[j].getHexValue64()));
          slot.length.store(n);
        }
        if (other.isValid())
          tree.removeChild(other, nullptr);
        pair.replace(other, state);
        state.replaceState(tree);
        ++stateGeneration;
      }
  }
  float depth(int k) const noexcept {
    return std::round(cables[k]->load(std::memory_order_relaxed) * 1000.f) /
           1000.f;
  }
  void processBlock(AudioBuffer<float> &buffer, MidiBuffer &midi) override {
    ScopedNoDenormals nd;
    if (!engine || buffer.getNumChannels() < 2) {
      buffer.clear();
      midi.clear();
      return;
    }
    auto &e = *engine;
    const unsigned panelInput = panelCC.ingest(
        midi, int(inputChannel->load()), stateGeneration.load());
    tunings.sync(e, selectedTable());
    e.freeWaves = freeWaves->load() > .5f;
    for (int j = 0; j < 8; ++j)
      e.wavePatch.connect(j, int(waveRowsIn[j]->load()));
    std::array<int, 8> connections{};
    for (int i = 0; i < 8; ++i) {
      const int wave = int(multWaves[i]->load());
      const int gate = int(multGates[i]->load());
      const int timing = int(multTimings[i]->load());
      connections[i] = timing ? ControlVoltage::timingBase + timing :
                       gate ? ControlVoltage::gateBase + gate : wave ? ControlVoltage::waveBase + wave : int(sockets[i]->load());
    }
    e.cv.connectMults(connections);
    e.organicDrift = organicDrift->load() > .5f;
    e.hqDrive = hqDrive->load() > .5f;
    e.audioBus.mixerDC = mixerDC->load() > .5f;
    e.utilityOversampling = oversampling->load() > .5f;
    for (int i = 0; i < 6; ++i)
      e.cv.audio[i] = int(utilityAudio[i]->load());
    const float t = pair.fraction(tone->load());
    const bool deep = deepTone->load() > .5f && pair.valid.load();
    auto morph = [deep,t](float v, const std::atomic<float> &other) {
      return deep ? TonePair::interpolate(v,other.load(),t) : v;
    };
    Rack::Values target{};
    for (int i = 0; i < 16; i++)
      target[i] =
          TonePair::interpolate(fx[i]->load(), pair.rack[i].load(), t, i == 8);
    for (int i = 0; i < 7; i++)
      e.jack[i] = int(jacks[i]->load());
    for (int i = 0; i < 2; ++i) {
      int row = int(triggerRoutesIn[i]->load());
      e.cv.trigger[i] = row ? ControlVoltage::route1 + row - 1 : int(utilities[i]->load());
    }
    for (int i = 0; i < 3; i++) {
      int j = 2 + i * 4;
      e.cv.atten[i] = {int(utilities[j]->load()), int(utilities[j + 1]->load()),
                       int(utilities[j + 2]->load()),
                       std::round(utilities[j + 3]->load() * 1000.f) / 1000.f};
    }
    e.clockOut.ppqn = PulseClock::resolutions[1 + int(outputPPQN->load())];
    e.clockOut.continuous = clockAlways->load() > .5f;
    e.arp.lockGrid = keyGrid->load() > .5f;
    auto clockSource = [&](int i, int direct, int base) {
      int row = int(clockRows[i]->load());
      return e.cv.timingSource(i, base, row ? base + row - 1 : direct);
    };
    e.modSync = clockSource(0, int(signals[0]->load()), Engine::firstSyncRow);
    e.bendRange = bendRange->load();
    e.mod.unipolarSquare = positiveSquare->load() > .5f;
    e.mod.extendAux = extendAux->load() > .5f;
    e.filterNoiseOut = filterNoiseOut->load() > .5f;
    e.cv.linkCutoff = linkCutoff->load() > .5f;
    e.clockPPQN = PulseClock::resolutions[int(clockPPQN->load())];
    e.stepInput = clockSource(1, int(signals[1]->load()), Engine::firstClockRow);
    e.resetInput = clockSource(2, int(signals[2]->load()), Engine::firstClockRow);
    for (int i = 0; i < 3; i++) {
      int j = 4 + 4 * i;
      e.cv.atten[3 + i] = {int(signals[j]->load()), int(signals[j + 1]->load()),
                           int(signals[j + 2]->load()),
                           std::round(signals[j + 3]->load() * 1000.f) /
                               1000.f};
    }
    for (int i = 0; i < 12; ++i) {
      int tap = int(returns[i]->load());
      int link = int(utilityLinks[i]->load());
      if (link || tap) {
        auto &row = e.cv.atten[i / 2];
        (i % 2 ? row.cv : row.source) = link ? linkSource(link) : ControlVoltage::mixerReturn + tap - 1;
      }
    }
    const int bassMode = int(anchor->load());
    float powered = TonePair::interpolate(fxOn->load(), pair.power.load(), t);
    auto val = [&](int i) {
      float v = p[i]->load(std::memory_order_relaxed);
      return i < 8 ? TonePair::interpolate(v, pair.core[i].load(), t) : v;
    };
    for (int k = 0; k < 72; ++k)
      e.matrix.depth[k / 12][k % 12] = depth(k);
    const float spacingOffset = e.matrix.depth[1][7],
                driveOffset = e.matrix.depth[2][5];
    applyEmber(e, val(10) > .5f);
    e.mod.rateHz = md[0]->load();
    e.mod.pitchCents = md[1]->load();
    e.mod.filterOctaves = md[2]->load();
    e.mod.pwm += md[3]->load();
    e.mod.floorDepth = md[4]->load();
    e.mod.auxHz *= 2 * md[5]->load();
    e.mod.auxOctaves += md[6]->load();
    e.velocityDepth = md[7]->load();
    e.pressureDepth = md[8]->load();
    e.mod.mainShape = int(mm[0]->load());
    e.mod.group = int(mm[1]->load());
    e.mod.auxShape = int(mm[2]->load());
    e.velocityTarget = int(mm[3]->load());
    e.pressureTarget = int(mm[4]->load());
    double hostQuarter = 0;
    double tempo = 120;
    if (auto *head = getPlayHead())
      if (auto pos = head->getPosition())
        if (auto bpm = pos->getBpm(); bpm && std::isfinite(*bpm) && *bpm > 0) {
          tempo = std::clamp(*bpm, 1., 999.);
          hostQuarter = 60000. / tempo;
        }
    hasHostTempo.store(hostQuarter > 0);
    if (ar[9]->load() >= 30)
      tempo = ar[9]->load();
    e.arp.repeatEnds = ar[7]->load() > .5f;
    e.arp.swing = std::clamp(double(ar[8]->load()) * .01, .22, .78);
    e.releaseChord = releaseChord->load() > .5f;
    e.gateHoldMs = ar[10]->load();
    e.arp.order = int(ar[0]->load());
    e.arp.octaves = int(ar[1]->load()) + 1;
    int div = int(ar[2]->load());
    e.arpDivision = div;
    e.arp.stepHz = div ? tempo / (60 * arpBeats[div]) : ar[4]->load();
    e.arp.gate = ar[5]->load() * .01;
    e.matrix.depth[1][7] =
        std::clamp(e.matrix.depth[1][7] + spacingOffset, -1.f, 1.f);
    e.matrix.depth[2][5] =
        std::clamp(e.matrix.depth[2][5] + driveOffset, -1.f, 1.f);
    auto updateSync = [&] {
      bool enabled = syncParams[0]->load() > .5f;
      for (int i = 0; i < 3; i++)
        e.hardSync[i] = enabled && syncParams[i + 1]->load() > .5f;
    };
    updateSync();
    e.route = int(mode[0]->load());
    e.res2 = mode[1]->load() > 0 ? dial[0]->load() : -1;
    if (deep)
      e.res2 = morph(e.res2 < 0 ? p[1]->load() : e.res2, pair.resonance2);
    e.tracking = morph(dial[1]->load(),pair.tracking);
    e.otherRoute = deep ? pair.route.load() : e.route;
    e.routeAmount = deep ? t : 0.f;
    e.vcaMode = int(mode[2]->load());
    e.multiTrigger = mode[3]->load() > 0;
    e.glideMs = dial[3]->load();
    e.glideType = int(curve->load());
    e.gatedGlide = gated->load() > .5f;
    e.legatoGlide = legato->load() > .5f;
    e.detune = dial[4]->load();
    e.volume = dial[5]->load();
    e.timeMs = dial[6]->load();
    e.spacingMs = dial[7]->load();
    e.depthMs = dial[8]->load();
    const int bucket = int(bucketLine->load());
    e.delayCircuit = bucket ? 2 + bucket : int(echo[0]->load());
    auto &clock = e.delayClock;
    auto updateDelayClock = [&] {
      clock.division = int(mode[4]->load());
      clock.extended = longDelay->load() > .5f;
      clock.source = clockSource(4, delayTapActive->load() > .5f ? DelayClock::tapped : int(echo[1]->load()),
                                 DelayClock::firstRow);
      clock.left = int(echo[2]->load());
      clock.cvMode = int(echo[3]->load());
      clock.quarter =
          clock.source == DelayClock::tapped ? 60000.f / delayBpm->load() :
          float(clock.source == 1 ? (div ? 60000. / tempo : 4000. / e.arp.stepHz)
                                  : hostQuarter);
    };
    updateDelayClock();
    int path = int(mode[5]->load());
    if (path)
      e.pingPong = path == 2;
    e.stageSaturation = stageSaturation->load() > .5f;
    e.resonanceBoost = resonanceBoost->load() > .5f;
    e.wideFilter = wide->load() > .5f;
    e.cutoff = TonePair::interpolate(
        float(cutoffHz(p[0]->load(), e.wideFilter)),
        float(cutoffHz(pair.core[0].load(), e.wideFilter)), t, true);
    e.res = val(1);
    e.spacing = val(2);
    e.drive = val(3);
    e.offsetPulses = pulseOptions[0]->load() > .5f;
    e.pitchVariance = mix[0]->load();
    e.drift += mix[1]->load();
    e.noiseHighPass = mix[3]->load();
    e.instrumentLevel = mix[4]->load();
    const bool blendMix = morphMixer->load() > .5f && pair.valid.load();
    const float mixT = blendMix ? t : 0.f;
    const float localModel = mix[5]->load(), otherModel = pair.mixerModel.load();
    e.asymmetric = TonePair::interpolate(localModel,otherModel,mixT);
    // When only one end uses the asymmetric circuit, keep its profile
    // intact throughout the crossfade. Ignore the inactive side's knobs.
    const float shapeT = !blendMix || !otherModel ? 0.f : localModel ? mixT : 1.f;
    auto profile = [shapeT](float local, const std::atomic<float> &other) {
      return TonePair::interpolate(local,other.load(),shapeT);
    };
    e.mixerTaper = profile(mixerTaper->load(),pair.taper);
    // Snap exact defaults after host normalization to preserve old renders.
    auto exact = [](float v, float original) {
      return std::abs(v-original) < .0001f ? original : v;
    };
    constexpr auto curveDefaults = MixerModel::original;
    e.mixerCurve = {exact(profile(mixNegative->load(),pair.negative), curveDefaults.negative),
                    exact(profile(mixPositive->load(),pair.positive), curveDefaults.positive),
                    exact(profile(mixKnee->load(),pair.knee), curveDefaults.knee)};
    const auto baseCents=e.cents;
    auto tuneOscillator = [&](int i) {
      auto &row=bank[i];
      e.cents[i] = baseCents[i] +
          dial[2]->load() + 1200.f * (row[1]->load() - 2.f) +
          (i ? MixerModel::tune(row[2]->load(), int(mix[2]->load()),
                                mix[6]->load() > .5f, e.hardSync[i - 1])
             : row[2]->load());
    };
    for (int i = 0; i < 4; ++i) {
      auto &route = audioRoute[i];
      e.mixerSource[i] = int(route[0]->load());
      e.pwmSource[i] = int(pulseOptions[1 + i]->load());
      e.fmSource[i] = int(route[1]->load());
      e.gainSource[i] = int(route[2]->load());
      e.fmHz[i] = route[3]->load();
      // Host normalization can round the midpoint of the bipolar range off
      // zero.
      if (std::abs(e.fmHz[i]) < .001f)
        e.fmHz[i] = 0;
      e.pulseDepth[i] = route[4]->load();
      e.gainDepth[i] = route[5]->load();
      auto &row = bank[i];
      e.oscillatorWave[i] = int(row[0]->load()) - 1;
      tuneOscillator(i);
      e.gain[i] *= morph(row[3]->load(),pair.levels[i]);
    }
    const bool longTimes = extended->load() > .5f;
    auto seconds = [&](int i) {
      const float current = float(envelopeMs(env[i]->load(), details[i].hi, longTimes));
      if (!deep)
        return current * .001f;
      const float other = float(envelopeMs(pair.contour[i].load(), details[i].hi, pair.extended.load()));
      return TonePair::interpolate(current,other,t,true) * .001f;
    };
    auto setEnvelope = [&](Engine::ADSR &a, int index) {
      a.attack = seconds(index);
      a.decay = seconds(index + 1);
      a.morphing = deep;
      a.sustain = morph(env[index + 2]->load(),pair.contour[index + 2]);
      a.release = seconds(index + 3);
    };
    setEnvelope(e.contour, 0);
    setEnvelope(e.amp, 5);
    e.envAmount += morph(env[4]->load(),pair.contour[4]);
    e.noise = morph(env[9]->load(),pair.contour[9]);
    e.delay = val(6);
    e.feedback = val(7);
    e.wave = int(val(8));
    int voices = 1 << std::clamp(int(val(9)), 0, 2);
    if (e.voiceLimit() != voices)
      e.setVoices(voices);
    e.setPriority(int(priority->load()));
    int pairedMode = int(unison->load());
    e.setAllocation(pairedMode ? 6 + pairedMode : int(allocation->load()));
    bool recording = sequences.recording.load() >= 0, run = ar[3]->load() > .5f;
    int gateInput = recording ? 0 : clockSource(3, int(signals[3]->load()), Engine::firstClockRow);
    if (gateInput != e.runInput)
      e.runHigh = false;
    e.runInput = gateInput;
    if (localRun != run) {
      localRun = run;
      syncPorts.transport = -1;
    }
    syncPorts.begin(clockRate, buffer.getNumSamples(), isNonRealtime(), e.stepInput,
                    gateInput || recording, seenState != stateGeneration.load());
    e.followMidi = syncPorts.receive != 0;
    if (!syncPorts.transmit && e.sendMidi)
      e.midiOut = {};
    e.sendMidi = syncPorts.transmit != 0;
    if (syncPorts.transport >= 0)
      run = syncPorts.transport != 0;
    if (gateInput)
      run = e.runHigh;
    e.mirrorMode = int(mirror->load());
    int channel = int(inputChannel->load());
    bridge.curve = int(velocityCurve->load());
    output.begin(1 + int(sendChannel->load()), sendKeys->load() > .5f,
                 sendPattern->load() > .5f, sendWheels->load() > .5f,
                 listening != channel);
    panelCC.send(*this, panelInput, incomingSlot.load() >= 0);
    if (listening != channel) {
      // A note-off on the old channel will no longer arrive. Release key
      // ownership without a panic that would suspend independent patterns.
      tunings.msb.fill(127);
      tunings.lsb.fill(127);
      bridge.releaseKeys(e);
      e.bendCents = e.mod.wheel = 0;
      listening = channel;
    }
    bridge.setHold(e, ar[6]->load() > .5f && !recording,
                   run != e.arp.active || recording);
    e.arp.resumeKeys = resumeKeys->load() > .5f;
    e.arp.queueChanges = queueChanges->load() > .5f;
    e.arp.avoidRepeats = avoidRepeats->load() > .5f;
    auto selectPattern = [&] {
      const unsigned generation = stateGeneration.load();
      const int selected = int(pattern->load());
      if (generation != seenState || sendProgram->load() < .5f || recording ||
          !selected || selected == incomingSlot.load())
        waitingProgram = -1;
      else if (selected != lastSelection)
        waitingProgram = sequences.slots[selected-1].length.load() ? selected-1 : -1;
      if (selected != lastSelection || generation != seenState)
        incomingSlot.store(-1);
      seenState = generation;
      lastSelection = selected;
      e.arp.configure(e, selected - 1, run, int(seqKeys->load()),
                      arpCVOnly->load() > .5f);
    };
    selectPattern();
    bridge.drain(e);
    auto *l = buffer.getWritePointer(0);
    auto *r = buffer.getWritePointer(1);
    bool external = getTotalNumInputChannels() == 2;
    std::array<float *, 14> taps{};
    for (int bus = 1; bus < 8; bus++)
      if (getChannelCountOfBus(false, bus) == 2)
        for (int ch = 0; ch < 2; ch++) {
          int index = getChannelIndexInProcessBlockBuffer(false, bus, ch);
          if (index >= 2 && index < buffer.getNumChannels())
            taps[2 * (bus - 1) + ch] = buffer.getWritePointer(index);
        }
    int pos = 0;
    float peak = 0;
    auto render = [&](int end) {
      while (pos < end) {
        e.external = external ? std::array<float, 2>{l[pos], r[pos]}
                              : std::array<float, 2>{};
        int status;
        while (syncPorts.next(pos, status)) {
          if (status == 0xf8)
            e.midiEdge = true;
          else if (syncPorts.receive == 2 && !gateInput && !recording) {
            run = status == 0xfa;
            syncPorts.transport = int(run);
            if (run) {
              e.pulseClock = {};
              e.midiOut = {};
              e.midiEdge = false;
              e.arp.suspended = false;
            }
            selectPattern();
          }
        }
        auto x = e.tick();
        syncPorts.emit(pos, e.arp.patternPlaying(), e.midiPulse);
        output.position = pos;
        if (waitingProgram >= 0 && waitingProgram == e.arp.slot) {
          output.program(waitingProgram);
          waitingProgram = -1;
        }
        output.follow(e.arp);
        for (int i = 0; i < 14; i++)
          if (taps[i])
            taps[i][pos] = i >= 12 ? (e.clockOut.high ? .8f : 0.f)
                           : i >= 10 ? .35f * e.preVolume[i - 10]
                                   : .25f * (i < 4   ? e.oscTap[i]
                                             : i < 6 ? e.delayTap[i - 4]
                                             : i < 8 ? e.vcfTap[i - 6]
                                                     : e.mixTap);
        l[pos] = .35f * x[0];
        r[pos] = .35f * x[1];
        rack->process(l[pos], r[pos], target, powered, bassMode);
        peak = std::max({peak, std::abs(l[pos]), std::abs(r[pos])});
        ++pos;
      }
    };
    for (auto event : midi) {
      if (event.numBytes >= 8 && event.data[0] == 240 && event.data[3] == 8) {
        render(std::clamp(event.samplePosition, 0, buffer.getNumSamples()));
        if (tunings.parse(event.data, event.numBytes, listening))
          tunings.sync(e, selectedTable(), event.data[1] == 127);
        continue;
      }
      if (event.numBytes == 2 && (event.data[0] & 240) == 192) {
        if (event.data[1] < 12 &&
            (!listening || (event.data[0] & 15) + 1 == listening)) {
          render(std::clamp(event.samplePosition, 0, buffer.getNumSamples()));
          setCurrentProgram(event.data[1]);
          if (incomingSlot.load() >= 0)
            panelCC.acceptProgram(int(pattern->load()));
          selectPattern();
        }
        continue;
      }
      if (event.numBytes != 3 &&
          !(event.numBytes == 2 && (event.data[0] & 240) == 208))
        continue;
      if (listening && (event.data[0] & 15) + 1 != listening)
        continue;
      auto type = event.data[0] & 240;
      int key = event.data[1];
      if (type==176 && panelCC.accepts(key) && event.data[2]<128) {
        render(std::clamp(event.samplePosition,0,buffer.getNumSamples()));
        const int choice=panelCC.receiveSwitch(key,event.data[2]);
        if(key>=74 && key<=77) tuneOscillator(key-74);
        else if(key>=80 && key<=83) {
          updateSync();
          for(int i=1;i<4;++i) tuneOscillator(i);
        } else if(key==85) e.glideType=choice;
        else if(key==86) e.gatedGlide=choice!=0;
        else if(key==87) e.legatoGlide=choice!=0;
        else if(key==88) e.pingPong=choice==2;
        else if(key==89) {
          if(choice && !hostQuarter && !echo[1]->load() &&
             !clockRows[4]->load() && !delayTapActive->load())
            panelCC.delaySource->setValueNotifyingHost(panelCC.delaySource->convertTo0to1(1));
          updateDelayClock();
        } else if(key==90) e.mod.unipolarSquare=choice!=0;
        else if(key==94) e.setVoices(1<<choice);
        else if(key==95) e.multiTrigger=choice!=0;
        continue;
      }
      if (type == 176 && (key == 100 || key == 101 || key == 6 || key == 98 ||
                          key == 99 || key == 121)) {
        int slot = tunings.controller(event.data[0] & 15, key, event.data[2]);
        if (slot >= 0) {
          render(std::clamp(event.samplePosition, 0, buffer.getNumSamples()));
          tableParam->setValueNotifyingHost(
              tableParam->convertTo0to1(float(slot)));
          tunings.sync(e, slot);
        }
        // CC121 clears RPN selection above and also resets live controls.
        if (key != 121)
          continue;
      }
      if (type != 128 && type != 144 && type != 208 && type != 224 &&
          !(type == 176 &&
            (key == 1 || key == 11 || key == 64 || key == 120 || key == 121 || key == 123)))
        continue;
      render(std::clamp(event.samplePosition, 0, buffer.getNumSamples()));
      output.position = std::max(0, std::min(pos, buffer.getNumSamples() - 1));
      bridge.handleIncomingMidiMessage(nullptr, event.getMessage());
      bridge.drain(e);
    }
    render(buffer.getNumSamples());
    if (e.stepInput && !e.clockPPQN)
      arpHz.store(e.arp.elapsed < 4 * clockRate ? float(e.arp.measured) : 0.f);
    else if (e.stepInput || e.followMidi)
      arpHz.store(float(e.pulseClock.hz));
    else
      arpHz.store(float(e.arpSpeed()));
    clockMs.store(clock.synced || (clock.extended && !clock.division) ? int(std::round(clock.base[1])) : 0);
    leftMs.store(int(std::round(clock.base[0])));
    const double dt = buffer.getNumSamples() / clockRate;
    const double echoHz = 1000. / std::max(35.f, clock.base[1]);
    echoFlash = std::fmod(echoFlash + dt * echoHz, 1.);
    // The yellow button follows tapped quarters even when Time is subdivided.
    const float tappedTempo = clock.synced && clock.source == DelayClock::tapped
                                ? 60000.f / clock.quarter : 0.f;
    if (tappedTempo != lastDelayTempo) tapFlash = 0;
    lastDelayTempo = tappedTempo;
    tapFlash = std::fmod(tapFlash + dt * tappedTempo / 60., 1.);
    // One coherent snapshot per block. Keep fast clocks steadily lit.
    panelLights.store((e.arp.rateLight() ? 1u : 0u)
                      | (e.mod.mainLight() ? 2u : 0u)
                      | (e.mod.auxLight() ? 4u : 0u)
                      | (tappedTempo > 0 && tapFlash < .28 ? 64u : 0u)
                      | (echoFlash < .28 || echoHz > 10 ? 8u : 0u)
                      | (clock.synced ? (clock.external() ? 16u : clock.source == DelayClock::tapped ? 0u : 32u) : 0u));
    midi.clear();
    midi.addEvents(output.events, 0, -1, 0);
    arpNote.store(e.arp.sounding);
    meter.store(int(peak * 10000));
  }
};
#include "SoundPanel.h"
#include "SoundStrip.h"
#include "InstrumentPanel.h"
struct Editor final : AudioProcessorEditor,
                      private MidiKeyboardState::Listener,
                      private Timer {
  Instrument &synth;
  Skin skin;
  PlateSwitch plateSwitch;
  PatchPanel bay;
  SoundStrip strip;
  TextButton studio{"Patch"}, sound{"Sound"}, flow{"Flow"}, modButton{"Mod"},
      arpButton{"Arp"}, audioButton{"Audio"}, fxButton{"FX"}, jackButton{"I/O"},
      cvButton{"CV"}, mixButton{"Mix"};
  MixPanel mixer;
  CVPanel cvPanel;
  RackPanel fxPanel;
  JackPanel jackPanel;
  AudioPanel audioPanel;
  ArpPanel arpPanel;
  ModPanel modPanel;
  FlowPanel routing;
  SoundPanel controls;
  InstrumentPanel front;
  TextButton panelButton{"Panel"};
  MidiKeyboardState state;
  Keys keys{state};
  std::array<PanelDial, 8> knobs;
  ComboBox wave, voices;
  ToggleButton ember{"Ember"};
  std::unique_ptr<State::ButtonAttachment> emberBind;
  std::array<std::unique_ptr<State::SliderAttachment>, 8> bindings;
  std::unique_ptr<State::ComboBoxAttachment> waveBind, voiceBind;
  bool longTimes = false, wideShown = false;
  float peak = 0;
  TooltipWindow help{this,650};
  Editor(Instrument &s)
      : AudioProcessorEditor(s), synth(s), strip(s, bay), mixer(s.state, s.tunings),
        cvPanel(s.state), fxPanel(s.state), jackPanel(s.state),
        audioPanel(s.state), arpPanel(s.state, s.sequences), modPanel(s.state),
        routing(s.state), controls(s.state, s.extended),
        front(s, bay, arpPanel, routing, controls) {
    jackPanel.clockIn.setTooltip(s.syncPorts.name + " In - 24 PPQN. Run follows Start and Stop.");
    jackPanel.clockOut.setTooltip(s.syncPorts.name + " Out - 24 PPQN. Run sends Start and Stop.");
    setLookAndFeel(&skin);
    state.addListener(this);
    addAndMakeVisible(front);
    addAndMakeVisible(keys);
    addAndMakeVisible(strip);
    addAndMakeVisible(panelButton);
    addChildComponent(bay);
    addAndMakeVisible(studio);
    addChildComponent(controls);
    addAndMakeVisible(sound);
    mixer.changed = [this] {
      synth.updateHostDisplay(AudioProcessorListener::ChangeDetails{}.withNonParameterStateChanged(true));
    };
    addChildComponent(mixer);
    addAndMakeVisible(mixButton);
    addChildComponent(cvPanel);
    addAndMakeVisible(cvButton);
    addChildComponent(fxPanel);
    addChildComponent(jackPanel);
    addAndMakeVisible(fxButton);
    addAndMakeVisible(jackButton);
    addChildComponent(audioPanel);
    addAndMakeVisible(audioButton);
    addChildComponent(arpPanel);
    addAndMakeVisible(arpButton);
    addChildComponent(modPanel);
    addAndMakeVisible(modButton);
    addChildComponent(routing);
    addAndMakeVisible(flow);
    panelButton.setTooltip("Open the full instrument. Click an active page again for compact controls.");
    sound.setTooltip("Edit the four oscillators and both envelopes.");
    mixButton.setTooltip("Adjust mixer saturation, tuning, oscillator drift and unison.");
    flow.setTooltip("Choose filter and VCA modes, voice allocation, glide and delay timing.");
    modButton.setTooltip("Assign the LFOs, modulation wheel, velocity and aftertouch.");
    arpButton.setTooltip("Play arpeggios or record and edit a step sequence.");
    studio.setTooltip("Patch modulation cables and adjust their depth.");
    audioButton.setTooltip("Route oscillator FM and pulse width modulation.");
    jackButton.setTooltip("Choose audio connections, MIDI channels and clock settings.");
    cvButton.setTooltip("Patch control voltages, attenuators, triggers and mults.");
    fxButton.setTooltip("Open the effects rack, bass anchor and tone morph options.");
    ember.setTooltip("Layer octaves, detuning, drift and modulation with the current sound.");
    wave.setTooltip("Choose the waveform used by oscillators set to Global.");
    voices.setTooltip("Set the number of notes that share the four oscillators.");
    for (auto *button :
         {&panelButton, &studio, &sound, &flow, &modButton, &arpButton, &audioButton,
          &fxButton, &jackButton, &cvButton, &mixButton}) {
      button->setClickingTogglesState(true);
      button->onClick = [this, button] {
        for (auto *other :
             {&panelButton, &studio, &sound, &flow, &modButton, &arpButton, &audioButton,
              &fxButton, &jackButton, &cvButton, &mixButton})
          if (other != button)
            other->setToggleState(false, dontSendNotification);
        if (!arpButton.getToggleState())
          synth.sequences.recording.store(-1);
        mixer.setVisible(mixButton.getToggleState());
        cvPanel.setVisible(cvButton.getToggleState());
        fxPanel.setVisible(fxButton.getToggleState());
        jackPanel.setVisible(jackButton.getToggleState());
        audioPanel.setVisible(audioButton.getToggleState());
        if(audioPanel.isVisible()) audioPanel.showMults(cvPanel);
        arpPanel.setVisible(arpButton.getToggleState());
        modPanel.setVisible(modButton.getToggleState());
        routing.setVisible(flow.getToggleState());
        bay.setVisible(studio.getToggleState());
        controls.setVisible(sound.getToggleState());
        bay.refresh();
        const bool full = panelButton.getToggleState();
        front.setVisible(full);
        front.pending = -1;
        for (auto &k : knobs) k.setVisible(!full);
        if (full) front.refresh();
        setSize(full ? 1400 : 960, full ? 690 : button->getToggleState() ? 744 : 450);
      };
    }
    for(auto &link:audioPanel.multLink)
      link.onClick=[this] {
        cvButton.setToggleState(true,sendNotificationSync);
        cvPanel.mult.setToggleState(true,sendNotificationSync);
      };
    bay.read = [this](int k) { return synth.depth(k); };
    bay.write = [this](int k, float v) {
      auto *param = synth.state.getParameter(routeId(k));
      param->setValueNotifyingHost(param->convertTo0to1(v));
    };
    bay.gesture = [this](int k, bool begin) {
      auto *param = synth.state.getParameter(routeId(k));
      if (begin)
        param->beginChangeGesture();
      else
        param->endChangeGesture();
    };
    addAndMakeVisible(ember);
    emberBind =
        std::make_unique<State::ButtonAttachment>(s.state, "ember", ember);
    addAndMakeVisible(wave);
    addAndMakeVisible(voices);
    wave.addItemList(waves, 1);
    voices.addItemList(modes, 1);
    wave.setTitle("Waveform");
    voices.setTitle("Voice mode");
    waveBind =
        std::make_unique<State::ComboBoxAttachment>(s.state, ids[8], wave);
    voiceBind =
        std::make_unique<State::ComboBoxAttachment>(s.state, ids[9], voices);
    for (int i = 0; i < 8; ++i) {
      auto &k = knobs[i];
      addAndMakeVisible(k);
      k.setTitle(names[i]);

      k.setName(names[i]);
      k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
      k.setTextBoxStyle(Slider::TextBoxBelow, true, 104, 22);
      k.setColour(Slider::rotarySliderFillColourId, i < 3   ? mint
                                                    : i < 6 ? gold
                                                            : coral);
      bindings[i] =
          std::make_unique<State::SliderAttachment>(s.state, ids[i], k);
      k.textFromValueFunction = [this, i](double v) {
        if (i == 0)
          return String(cutoffHz(v, synth.wide->load() > .5f), 0) + " Hz";
        if (i == 4 || i == 5)
          return String(envelopeMs(v, i == 4 ? 3000 : 5000,
                                   synth.extended->load() > .5f),
                        0) +
                 " ms";
        if (i == 2)
          return String(v, 2) + " oct";
        if (i == 3)
          return String(v, 2) + "x";
        return String(v * 100, 0) + "%";
      };
      k.updateText();
    }
    addAndMakeVisible(plateSwitch);
    plateSwitch.setToggleState(synth.colourPanels, dontSendNotification);
    plateSwitch.onClick = [this] { updatePlates(); };
    updatePlates();
    SoundHelp::install(*this);
    panelButton.setToggleState(true, sendNotificationSync);
    startTimerHz(30);
  }
  void updatePlates() {
    const bool colour = plateSwitch.getToggleState();
    synth.colourPanels = colour;
    skin.graphite = !colour;
    front.finish(colour);
    for (int i = 0; i < 8; ++i) {
      knobs[i].onLightPlate(colour && (i < 3 || i >= 6));
      controls.knobs[i].onLightPlate(colour);
    }
    for (auto* k : {&arpPanel.speed, &arpPanel.gate, &arpPanel.swing})
      k->onLightPlate(colour);
    bay.colourRail = colour;
    repaint();
  }
  ~Editor() override {
    stopTimer();
    state.allNotesOff(1);
    state.removeListener(this);
    setLookAndFeel(nullptr);
  }
  void timerCallback() override {
    strip.refresh();
    if (front.isVisible()) front.refresh();
    peak = std::max(.84f * peak, synth.meter.load() * .0001f);
    bay.refresh();
    if (wideShown != (synth.wide->load() > .5f)) {
      wideShown = !wideShown;
      knobs[0].updateText();
    }
    if (longTimes != (synth.extended->load() > .5f)) {
      longTimes = !longTimes;
      knobs[4].updateText();
      knobs[5].updateText();
      for (auto &k : controls.knobs)
        k.updateText();
    }
    if(audioPanel.isVisible()) audioPanel.showMults(cvPanel);
    if (cvPanel.isVisible()) {
      bool patched = std::any_of(synth.waveRowsIn.begin(), synth.waveRowsIn.end(),
                                 [](auto *v){ return v->load() == 1; });
      patched |= std::any_of(synth.clockRows.begin(), synth.clockRows.end(),
                             [](auto *v){ return v->load() == 1; });
      patched |= std::any_of(synth.utilityLinks.begin(), synth.utilityLinks.end(),
                             [](auto *v){ return v->load() == 2; });
      if (cvPanel.firstToOsc != patched) {
        cvPanel.firstToOsc = patched;
        cvPanel.repaint();
      }
    }
    if (mixer.isVisible())
      mixer.refresh();
    if (controls.isVisible())
      controls.refreshTunes();
    if (routing.isVisible())
      routing.update(synth.clockMs.load(), synth.unison->load() > 0,
                     synth.leftMs.load());
    if (arpPanel.isVisible()) {
      arpPanel.setFollowing(synth.clockPatched());
      arpPanel.update(synth.arpNote.load(), synth.arpHz.load());
    }
    repaint(890, 0, 70, 65);
  }
  void handleNoteOn(MidiKeyboardState *, int, int n, float v) override {
    synth.bridge.handleIncomingMidiMessage(nullptr,
                                           MidiMessage::noteOn(1, n, v));
  }
  void handleNoteOff(MidiKeyboardState *, int, int n, float) override {
    synth.bridge.handleIncomingMidiMessage(nullptr, MidiMessage::noteOff(1, n));
  }
  void resized() override {
    strip.setBounds(10, 59, 940, 36);
    bay.setBounds(10, 276, 940, 286);
    controls.setBounds(bay.getBounds());
    routing.setBounds(bay.getBounds());
    modPanel.setBounds(bay.getBounds());
    arpPanel.setBounds(bay.getBounds());
    audioPanel.setBounds(bay.getBounds());
    fxPanel.setBounds(bay.getBounds());
    jackPanel.setBounds(bay.getBounds());
    cvPanel.setBounds(bay.getBounds());
    mixer.setBounds(bay.getBounds());
    int tabX = 471;
    for (auto *button :
         {&sound, &mixButton, &flow, &modButton, &arpButton, &studio,
          &audioButton, &jackButton, &cvButton, &fxButton}) {
      int width =
          button == &sound || button == &studio || button == &audioButton ? 56
          : button == &flow                                               ? 44
          : button == &fxButton || button == &cvButton || button == &jackButton
              ? 36
              : 40;
      button->setBounds(tabX, 16, width, 34);
      tabX += width + 2;
    }
    ember.setBounds(394, 16, 76, 34);
    plateSwitch.setBounds(139, 16, 34, 34);
    wave.setBounds(180, 16, 95, 34);
    voices.setBounds(279, 16, 112, 34);
    for (int i = 0; i < 8; ++i)
      knobs[i].setBounds(16 + 116 * i, 146, 116, 112);
    keys.setBounds(16, getHeight() - 166, 928, 150);
    front.setBounds(0, 0, 1400, 690);
    panelButton.setBounds(10, 59, 104, 36);
    if (front.isVisible()) keys.setBounds(188, 543, 1203, 137);
    keys.setKeyWidth(front.isVisible() ? 41.5f : 32.f);
  }
  void paint(Graphics &g) override {
    g.fillAll(base);
    modulePlate(g, {10, 106, 354, 162}, synth.colourPanels ? leafPlate : printInk);
    modulePlate(g, {370, 106, 110, 162}, printInk);
    modulePlate(g, {486, 106, 226, 162}, printInk);
    modulePlate(g, {718, 106, 232, 162}, synth.colourPanels ? redPlate : printInk);

    g.setColour(ink);
    g.setFont(panelType(24,.042f,true));
    g.drawFittedText("BENTRIARCH", 12, 8, 121, 48, Justification::centredLeft, 1);
    g.setFont(panelType(16,.045f));
    for (int i = 0; i < 8; ++i) {
      g.setColour(knobs[i].lightPlate ? printInk : ink);
      g.drawText(String(names[i]).toUpperCase(), 16 + i * 116, 118, 116, 26, Justification::centred);
    }
    g.setColour(ink);

    float level = 1 + Decibels::gainToDecibels(peak, -60.f) / 60;
    for (int i = 0; i < 9; ++i) {
      g.setColour(i < level * 9 ? (i > 7 ? coral : mint) : panel);
      g.fillRect(935, 49 - i * 4, 11, 3);
    }
  }
};
AudioProcessorEditor *Instrument::createEditor() { return new Editor(*this); }
} // namespace
AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new Instrument(); }

#if JUCE_PLUGINHOST_VST3
#include "CableCheck.h"
#include "RackCheck.h"
#include "SequenceCheck.h"
#endif
