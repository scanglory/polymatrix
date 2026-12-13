#pragma once
#include "Atlanta.h"
#include "UtilityAudio.h"
namespace Factory {
struct Sound {
  const char *name;
  const char *family;
  int part;
  bool atlanta = true, rack = false, cv = false, mix = false, echo = false;
  int steps = 0;
  bool alloy = false, anchor = false, returns = false;
};
constexpr Sound bank[]{
    {"Initial saw", "Init", -1},
    {"After Hours 808", "Bass", 0},
    {"Weight 808", "Bass", 0, true, true},
    {"Wide Body 808", "Bass", 0, true, true, false, false, false, 0, false,
     true},
    {"Asymmetric 808", "Bass", 0, true, false, false, true},
    {"Night Shift 808", "Bass", 0, false},
    {"Glass", "Bell", 1},
    {"Glass in orbit", "Bell", 1, true, true},
    {"Glass Alloy", "Bell", 1, true, false, false, false, false, 0, true},
    {"Glass dark echo", "Bell", 1, true, false, false, false, true},
    {"Glass Return", "Bell", 1, true, false, false, false, true, 0, false,
     false, true},
    {"Night Shift pluck", "Bell", 1, false},
    {"Dusk", "Chords", 2},
    {"Dusk in motion", "Chords", 2, true, true},
    {"Dusk detuned", "Chords", 2, true, false, false, true},
    {"Dusk pulse", "Chords", 2, true, false, true},
    {"Night Shift pad", "Chords", 2, false},
    {"Haze", "Lead", 3},
    {"Haze wide", "Lead", 3, true, true},
    {"Steps", "Arp", 2, true, false, false, false, false, 1},
    {"Steps in motion", "Arp", 2, true, false, false, false, false, 2}};
template <class Set, class Note>
void recipe(const Sound &sound, Set set, Note note) {
  auto [name, family, part, atlanta, rack, cv, mix, echo, steps, alloy,
        anchor, returns] = sound;
  if (part < 0)
    return;
  // Existing factory sounds were voiced with all oscillators stacked.
  set("allocation", 0);
  if (atlanta) {
    atlantaPart(part, set, note);
    if (steps) {
      set("voices", 0);
      set("attack", 3);
      set("release", 80);
      set("arpOn", 1);
      set("arpGate", 54);
      set("tapBpm", 128);
      set("swing", 56);
      set("arpOrder", 1);
      set("repeatEnds", 0);
      set("mainHz", .07f);
      set("wet", .21f);
      set("feedback", .25f);
      set("echoCircuit", 2);
      set("echoClock", 1);
      set("division", 4);
      set("echoLeft", 3);
      if (steps == 2) {
        set("signal0", 1);
        set("signal4", ControlVoltage::sampleHold);
        set("signal6", ControlVoltage::cut1);
        set("signal7", .47f);
        set("signal8", ControlVoltage::sampleHold);
        set("signal10", ControlVoltage::cut2);
        set("signal11", .35f);
        set("signal12", ControlVoltage::auxTriangle);
        set("signal14", ControlVoltage::mix);
        set("signal15", .13f);
      }
    }
    if (alloy) {
      // Ring-modulate the high pair. Follow the filter contour on the fifth.
      set("utility2", ControlVoltage::osc2);
      set("utility3", ControlVoltage::osc3);
      set("utilityAudio1", UtilityAudio::mixer2);
      set("utility6", ControlVoltage::osc3);
      set("utility7", ControlVoltage::filterEG);
      set("utility9", .12f);
      set("utilityAudio2", UtilityAudio::mixer3);
    }
    if (echo) {
      set("echoCircuit", 2);
      set("echoClock", 1);
      set("tapBpm", 128);
      set("division", 4);
      set("echoLeft", 3);
      if (returns) {
        // The stereo echoes share a mixer channel. Unpatching leaves it silent.
        set("jackIn0", 1);
        set("noise", 1);
        set("utilityReturn0", ControlVoltage::delayReturn1 - ControlVoltage::mixerReturn + 1);
        set("utilityReturn2", ControlVoltage::delayReturn2 - ControlVoltage::mixerReturn + 1);
        set("utility5", .85f);
        set("utility9", .65f);
        set("utilityAudio1", UtilityAudio::noise);
        set("utilityAudio2", UtilityAudio::noise);
      }
    }
    if (mix) {
      // Isolate mixer changes on bass, oscillator movement on chords.
      if (part == 0)
        set("mixerCurve", 1);
      else {
        set("pitchVar", 12.f);
        set("pitchWander", 4.f);
      }
    }
    if (cv) {
      // Four filter pulses per bar with a slower counter-motion on the right.
      set("utility0", 2);
      set("filterAttack", 52);
      set("filterRelease", 416.75f);
      set("utility2", 3);
      set("utility4", 1);
      set("utility5", .63f);
      set("utility6", 2);
      set("utility8", 2);
      set("utility9", -.27f);
      set("auxRate", .5333333f);
      set("utility10", 3);
      set("utility12", 5);
      set("utility13", -.72f);
    }
    if (rack) {
      set("fxOn", 1);
      if (part == 0) {
        set("fxWeight", .62f);
        set("fxBite", .48f);
        set("fxComp", .16f);
        set("fxSub", .04f);
        if (anchor) {
          set("fxChorus", .85f);
          set("fxRoom", .25f);
          set("fxWidth", 1.75f);
          set("fxAnchor", 5);
        }
      } else {
        set("fxMotion", part == 1 ? .54f : .36f);
        set("fxSpace", part == 1 ? .94f : .68f);
        set("fxBite", .16f);
        set("fxFreq", 2300);
        set("fxGain", 2.5f);
      }
    }
  } else {
    set("wave", 3);
    set("voices", part == 2 ? 2 : 0);
    if (part == 0) {
      set("spread", 0);
      set("space", 0);
      set("cutoff", 410);
      set("res", .06f);
      set("drive", 2.15f);
      set("attack", 3);
      set("ampDecay", 870);
      set("ampSustain", .32f);
      set("release", 94);
      set("osc2Shape", 3);
      set("osc2Level", .42f);
      set("osc3Level", .14f);
      set("osc3Range", 3);
      set("osc4Level", 0);
      set("glide", 84);
      set("legatoGlide", 1);
      set("filterAttack", 2);
      set("filterDecay", 63);
      set("filterSustain", 0);
      for (int i = 0; i < 3; i++)
        set("patch_2_" + String(i), 1);
      for (int p : {0, 64}) {
        note(p, 29, 6);
        note(p + 7, 29, 2);
        note(p + 10, 29, 3.25);
        note(p + 13, 41, 1.7);
        note(p + 16, 25, 5);
        note(p + 22, 25, 1.4);
        note(p + 26, 32, 2.25);
        note(p + 28, 29, 2.3);
        note(p + 32, 27, 5.5);
        note(p + 38, 27, 1);
        note(p + 41, 39, 2.25);
        note(p + 43, 27, 3);
        note(p + 48, 24, 6);
        note(p + 55, 24, 2);
        note(p + 58, 36, 1.25);
        note(p + 59, 29, p ? 2.5 : 3.6);
      }
    } else if (part == 1) {
      set("osc2Range", 4);
      set("osc2Level", .3f);
      set("osc3Range", 3);
      set("osc3Tune", 702);
      set("osc3Level", .41f);
      set("osc4Shape", 3);
      set("osc4Level", .25f);
      set("cutoff", 1450);
      set("envDepth", 2);
      set("filterAttack", 2);
      set("attack", 2);
      set("ampDecay", 365);
      set("ampSustain", .065f);
      set("release", 325);
      set("wet", .30f);
      set("timeMs", 312.5f);
      set("offsetMs", -104);
      set("cross", 2);
      set("feedback", .35f);
      for (int p : {0, 64}) {
        note(p, 77, 2);
        note(p + 3, 72, 1);
        note(p + 6, 68, 2);
        note(p + 10, 72, 1);
        note(p + 14, 79, 1);
        note(p + 16, 80, 2);
        note(p + 22, 77, 1.5);
        note(p + 25, 72, 2);
        note(p + 30, 68, 1);
        note(p + 32, 75, 2);
        note(p + 35, 70, 1);
        note(p + 38, 67, 1);
        note(p + 43, 70, 2);
        note(p + 48, 72, 2);
        note(p + 54, p ? 80 : 76, 1);
        note(p + 56, 77, 1);
        note(p + 59, 72, 2);
      }
    } else {
      set("wave", 2);
      set("osc2Shape", 1);
      set("osc2Level", .36f);
      set("cutoff", 940);
      set("space", .75f);
      set("attack", 185);
      set("release", 510);
      set("patch_1_6", .12f);
      set("spread", 7);
      int chords[][4] = {{53, 60, 65, 68},
                         {49, 56, 60, 65},
                         {51, 58, 63, 67},
                         {48, 55, 60, 64}};
      for (int i = 0; i < 8; i++)
        for (int key : chords[i % 4])
          note(i * 16, key, i == 7 ? 9 : 13);
    }
  }
}
} // namespace Factory
