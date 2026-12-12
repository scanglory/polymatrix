#include "Engine.h"
#include <iostream>
#include <stdexcept>
void require(bool ok) {
  if (!ok)
    throw std::runtime_error("performance regression");
}
int main() {
  for (int mode : {2, 4})
    for (int policy = 1; policy <= 6; policy++) {
      Engine e(48000);
      e.setVoices(mode);
      e.setAllocation(policy);
      for (int key = 60; key < 60 + mode; key++)
        e.on(key);
      e.on(72);
      require(e.assignedPitches()[0] == 72);
      e.off(72);
      require(e.voiceActive(0) == (policy > 3));
      if (policy > 3)
        require(e.assignedPitches()[0] == 60);
      for (int key = 60; key < 60 + mode; key++)
        e.off(key);
      e.on(52);
      int next = (policy - 1) % 3 == 1 ? (mode == 2 ? 2 : 1) : 0;
      require(e.assignedPitches()[next] == 52 && e.voiceActive(next));
      if (mode == 2)
        require(e.assignedPitches()[next + 1] == 52);
    }
  std::cout << "Duo and four-note rotation, steal, restore, reset and paired "
               "allocation PASS\n";
  for (int rate : {44100, 48000, 96000})
    for (int route : {0, 1, 2}) {
      Engine e(rate);
      e.candidate = 1;
      e.factor = 4;
      e.gain = {};
      e.vcaMode = 2;
      e.wideFilter = true;
      e.res = 1;
      e.spacing = 0;
      e.route = route;
      e.cutoff = 1000;
      float peak = 0;
      int crossings = 0;
      float last = 0;
      for (int i = 0; i < rate; i++) {
        auto x = e.tick()[1];
        require(std::isfinite(x) && std::abs(x) < 1);
        if (i >= rate / 2) {
          peak = std::max(peak, std::abs(x));
          if (x > 0 && last <= 0)
            crossings++;
        }
        last = x;
      }
      require(peak > .01f && std::abs(crossings * 2 - 1000) < 5);
      std::cout << rate << " Hz route " << route << " peak " << peak << " tone "
                << crossings * 2 << " Hz PASS\n";
    }
  for (int count : {1, 2}) {
    float last = 0, firstRms = 0;
    for (float level : {.125f, .25f, .5f, .75f, 1.f}) {
      Engine e(48000, .155f);
      e.factor = 4;
      e.candidate = 1;
      e.amp.curved = true;
      e.wave = 2;
      e.gain = {level, count == 2 ? level : 0.f, 0, 0};
      e.cents[1] = 700;
      e.detune = 0;
      e.cutoff = 18000;
      e.spacing = 0;
      e.res = 0;
      e.amp.sustain = 1;
      e.drive = 3;
      e.on(57);
      double power = 0;
      for (int n = 0; n < 48000; n++) {
        auto x = e.tick()[0];
        if (n >= 24000)
          power += x * x;
      }
      float rms = std::sqrt(power / 24000.);
      require(rms > last);
      last = rms;
      if (level == .125f)
        firstRms = rms;
      if (level == 1.f)
        require(rms < 7.9f * firstRms);
      std::cout << count << " oscillator(s), level " << level << ", RMS " << rms
                << ", relative compression "
                << 20 * std::log10(rms / (level * 8 * firstRms)) << " dB"
                << std::endl;
    }
  }
}
