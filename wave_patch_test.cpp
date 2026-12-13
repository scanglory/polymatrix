#include "Engine.h"
#include <iostream>
#include <stdexcept>
static void require(bool ok, const char *why) {
  if (!ok)
    throw std::runtime_error(why);
}
int main() {
  using CV = ControlVoltage;
  for (int sr : {44100, 48000, 96000}) {
    for (int row = 0; row < 6; ++row) {
      Engine direct(sr), via(sr);
      for (auto *e : {&direct, &via}) {
        e->setVoices(1);
        e->wave = 3;
        e->factor = 4;
        e->oscillatorWave[0] = 1;
        e->oscillatorWave[2] = 4;
        e->cents = {0, 700, -100, -1100};
        e->fmHz = {53, 0, -25, 0};
        e->pulseDepth = {.12f, 0, .18f, 0};
        e->on(57);
      }
      direct.fmSource[0] = 2;
      direct.pwmSource[0] = 3;
      direct.fmSource[2] = 2;
      via.cv.atten[row] = {CV::osc2, 0, 0, 1};
      for (int j : {0, 1, 4})
        via.wavePatch.connect(j, row + 1);
      for (int n = 0; n < sr / 10; n++) {
        auto a = direct.tick(), b = via.tick();
        require(a == b && direct.oscTap == via.oscTap, "direct versus utility");
      }
    }
    Engine e(sr);
    e.cv.atten[0] = {CV::dc, 0, 0, .3f};
    e.cv.atten[1] = {CV::dc, 0, CV::pitch2, -.2f};
    e.wavePatch.connect(1, 2);
    e.tick();
    require(std::abs(e.wavePatch.value[1] - .1f) < .00001f &&
                std::abs(e.cv.output[1] - .1f) < .00001f,
            "summed normal");
    e.wavePatch.connect(2, 1);
    e.tick();
    require(e.wavePatch.value[1] == -.2f && e.cv.output[1] == -.2f,
            "normal interrupted");
    e.wavePatch.connect(2, 0);
    e.tick();
    require(std::abs(e.cv.output[1] - .1f) < .00001f, "normal restored");
    for (int row = 0; row < 6; ++row)
      e.cv.atten[row] = {CV::osc1 + row % 4, CV::osc4 - row % 4, 0, -.5f};
    e.fmHz = {2000, -2000, 1500, -1500};
    e.pulseDepth = {.45, -.45, .45, -.45};
    e.on(92);
    for (int n = 0; n < sr; ++n) {
      if (n % 31 == 0)
        for (int j = 0; j < 8; ++j)
          e.wavePatch.connect(j, (n + j) % 7);
      auto out = e.tick();
      require(std::isfinite(out[0] + out[1]), "feedback");
      for (auto &s : e.wavePatch.transitions)
        require(std::abs(s.last) <= 2, "switch bound");
    }
    std::cout << sr
              << " Hz six utility/direct nulls, shared FM and PWM, cascade "
                 "break/restore, eight-jack feedback stress PASS\n";
  }
}
