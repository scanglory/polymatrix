#include "Ember.h"
#include "Engine.h"
#include "PatchFile.h"
#include "Preset.h"
#include <fstream>
#include <iostream>
#include <vector>

// Same note schedule and output gain on both passes.
int renderDemo(int version) {
  constexpr int rate = 48000;
  std::vector<float> audio;
  float peak = 0;
  if (version == 10) {
    for (bool ember : {false, true}) {
      Engine e(rate, .155f);
      e.candidate = 1;
      e.factor = 4;
      e.amp.curved = e.contour.curved = true;
      applyEmber(e, ember);
      if (ember) {
        e.cutoff = 620;
        e.res = .58f;
        e.drive = 2.4f;
        e.delay = .34f;
        std::ofstream preset("build/Ember.bent");
        preset << presetText(e);
      }
      constexpr int notes[] = {45, 52, 57, 60, 47, 55, 59, 62, 43, 50, 55, 59};
      auto begin = audio.size();
      double energy = 0;
      for (int n = 0; n < 8 * rate; ++n) {
        for (int j = 0; j < 12; ++j) {
          if (n == j * rate / 2)
            e.on(notes[j]);
          if (n == j * rate / 2 + rate * 3 / 4)
            e.off(notes[j]);
        }
        for (float v : e.tick()) {
          if (!std::isfinite(v))
            return 1;
          energy += double(v) * v;
          audio.push_back(v);
        }
      }
      if (energy < 1)
        return 2;
      float gain = std::sqrt((audio.size() - begin) / energy);
      for (size_t i = begin; i < audio.size(); i++) {
        audio[i] *= gain;
        peak = std::max(peak, std::abs(audio[i]));
      }
    }
  } else if (version == 9) {
    Matrix tidal;
    std::ifstream input("patches/tidal.matrix");
    if (!readPatch(input, tidal))
      return 4;
    for (bool patched : {false, true}) {
      Engine e(rate, .155f);
      e.wave = 4;
      e.candidate = 1;
      e.factor = 4;
      e.amp.curved = e.contour.curved = true;
      if (patched)
        e.matrix = tidal;
      constexpr int notes[] = {45, 52, 57, 60, 43, 50, 55, 59,
                               41, 48, 53, 57, 40, 47, 52, 56};
      for (int i = 0; i < 7 * rate; ++i) {
        for (int j = 0; j < 16; ++j) {
          int start = j * 3 * rate / 8;
          if (i == start)
            e.on(notes[j]);
          if (i == start + rate / 2)
            e.off(notes[j]);
        }
        e.mod.wheel = std::clamp((float(i) / rate - 3) / 2, 0.f, 1.f);
        for (float x : e.tick()) {
          if (!std::isfinite(x))
            return 1;
          peak = std::max(peak, std::abs(x));
          audio.push_back(x);
        }
      }
    }
  } else if (version == 8) {
    for (int section = 0; section < 4; ++section) {
      Engine e(rate, .155f);
      e.wave = 4;
      e.count = 1;
      e.candidate = 1;
      e.factor = 4;
      e.cutoff = 1500;
      e.res = .48f;
      e.amp.curved = true;
      e.on(52);
      e.mod.pitchCents = section == 1 ? 42 : 0;
      e.mod.pwm = section == 2 ? .09f : 0;
      e.mod.rateHz = section == 2 ? 1.4f : 5.f;
      e.mod.auxHz = .8f;
      e.mod.auxOctaves = section == 3 ? 2.8f : 0;
      for (int n = 0; n < rate * 3; ++n) {
        if (n == rate / 4)
          e.mod.wheel = 1;
        if (n == rate * 5 / 2)
          e.off(52);
        for (float v : e.tick()) {
          if (!std::isfinite(v))
            return 1;
          peak = std::max(peak, std::abs(v));
          audio.push_back(v);
        }
      }
    }
  } else
    for (bool colored : {false, true}) {
      Engine e(rate);
      e.candidate = 1;
      e.factor = 4;
      e.amp = {.045f, .17f, .57f, .38f, colored};
      e.contour = {.018f, .31f, .20f, .2f, colored};
      e.cutoff = 360;
      e.envAmount = 3.5;
      e.multiTrigger = true;
      e.delay = colored ? .46f : 0.f;
      e.timeMs = 375;
      e.spacingMs = -125;
      e.feedback = .48f;
      e.pingPong = true;
      constexpr int notes[]{45, 52, 60, 64, 48, 55, 62, 67};
      for (int n = 0; n < 8 * rate; ++n) {
        for (int j = 0; j < 8; ++j) {
          int start = (j / 4) * 2 * rate + (j % 4) * rate * 3 / 8;
          if (n == start)
            e.on(notes[j]);
          if (n == start + rate * 5 / 8)
            e.off(notes[j]);
        }
        for (float x : e.tick()) {
          if (!std::isfinite(x))
            return 1;
          peak = std::max(peak, std::abs(x));
          audio.push_back(x);
        }
      }
    }
  if (peak < .01f)
    return 2;
  std::ofstream out("build/Bentriarch-" + std::string(version < 10 ? "0" : "") +
                        std::to_string(version) + ".wav",
                    std::ios::binary);
  auto put = [&](uint32_t n, int count = 4) {
    out.write(reinterpret_cast<char *>(&n), count);
  };
  out << "RIFF";
  put(36 + audio.size() * 2);
  out << "WAVEfmt ";
  put(16);
  put(1, 2);
  put(2, 2);
  put(rate);
  put(rate * 4);
  put(4, 2);
  put(16, 2);
  out << "data";
  put(audio.size() * 2);
  for (float x : audio)
    put(int(std::lround(x * 24000 / peak)), 2);
  return out.good() ? 0 : 3;
}

int main() {
  return renderDemo(7) || renderDemo(8) || renderDemo(9) || renderDemo(10);
}
