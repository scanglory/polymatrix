#include "Preset.h"
#include <iostream>
#include <stdexcept>
void check(bool b) {
  if (!b)
    throw std::runtime_error("preset or allocator regression");
}
int main() {
  Engine voice(48000);
  for (int n : {48, 52, 55, 60, 64})
    voice.on(n);
  check(voice.assignedPitches() == std::array<float, 4>{52, 55, 60, 64});
  voice.setVoices(2);
  check(voice.assignedPitches() == std::array<float, 4>{60, 60, 64, 64});
  voice.setVoices(1);
  check(voice.assignedPitches() == std::array<float, 4>{64, 64, 64, 64});
  voice.off(64);
  check(voice.assignedPitches()[0] == 60);
  voice.setVoices(4);
  check(voice.assignedPitches() == std::array<float, 4>{48, 52, 55, 60});
  std::cout << "PASS last-note priority, duo pairs, held-key restoration\n";
  for (int rate : {44100, 48000, 96000})
    for (int voices : {1, 2, 4}) {
      Engine a(rate, .155f);
      a.setVoices(voices);
      a.candidate = 1;
      a.factor = 4;
      a.wave = 4;
      a.route = voices == 4 ? 2 : voices - 1;
      a.amp.curved = a.contour.curved = true;
      a.delay = .45f;
      a.pingPong = true;
      a.feedback = .62f;
      a.timeMs = 210;
      a.cents = {-14, 5, 1200, -1200};
      a.gain = {.7f, .9f, .55f, .5f};
      a.res2 = .63f;
      a.spacing = -.45f;
      a.mod.auxHz = .75f;
      a.noise = .03f;
      a.matrix.set(0, 4, .55f);
      a.matrix.set(1, 7, -.65f);
      auto text = presetText(a);
      std::istringstream stream(text);
      auto b = readPreset(stream, rate);
      check(b && presetText(*b) == text);
      for (auto malformed : {text.substr(0, text.size() - 5), text + "extra",
                             std::string("Bentriarch 9\n")}) {
        std::istringstream bad(malformed);
        check(!readPreset(bad, rate));
      }
      float peak = 0;
      for (int i = 0; i < rate; ++i) {
        for (auto *e : {&a, b.get()}) {
          if (i == 0)
            e->on(48);
          if (i == rate / 8)
            e->on(55);
          if (i == rate / 4)
            e->on(60);
          if (i == rate / 2)
            e->off(60);
          if (i == rate * 3 / 4) {
            e->off(48);
            e->off(55);
          }
        }
        auto frame = a.tick();
        check(frame == b->tick());
        peak = std::max(peak, std::abs(frame[0]));
      }
      check(peak > .001f && presetText(a) == text);
      std::cout << rate << " Hz voices " << voices
                << " stereo sample equality PASS\n";
    }
}
