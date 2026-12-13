#include "Engine.h"
#include <iostream>
#include <stdexcept>
using CV = ControlVoltage;
static void require(bool condition, const char *message) {
  if (!condition)
    throw std::runtime_error(message);
}
int main() {
  CV c;
  CV::Inputs signals{};
  signals[CV::dc] = 1;
  signals[CV::wheel] = .25f;
  c.atten[0] = {CV::dc, CV::wheel, CV::open, -.5f};
  c.atten[1] = {CV::dc, CV::dc, CV::pitch1, .375f};
  c.atten[2] = {CV::dc, CV::dc, CV::pitch3, -.125f};
  c.process(signals, 1);
  require(c.output[0] == -.25f && c.output[1] == .125f, "DC and additive CV");
  require(c.values[CV::pitch1] == .125f && c.values[CV::pitch2] == .125f &&
              c.values[CV::pitch3] == -.125f && c.values[CV::pitch4] == -.125f,
          "pitch normal");
  c.trigger[0] = CV::utility1;
  c.process(signals, 1);
  require(c.output[1] == .375f, "trigger breaks 1 to 2");
  c.trigger[0] = CV::keys;
  c.atten[0].target = CV::cut1;
  c.process(signals, 1);
  require(c.values[CV::cut2] == -.25f && !c.patched[CV::cut2], "cutoff normal");
  c.atten[3].target = CV::cut2;
  c.process(signals, 1);
  require(c.values[CV::cut2] == 0 && c.patched[CV::cut2], "silent cable");
  c.atten[3].amount = .5f;
  c.process(signals, 1);
  require(c.values[CV::cut2] == .5f && c.values[CV::cut1] == -.25f, "override");
  c.atten[3].target = CV::cut1;
  c.process(signals, .5f);
  require(c.values[CV::cut2] == .375f && c.values[CV::cut1] == 0, "smooth relink");
  c.atten[3] = {};
  c.linkCutoff = false;
  c.process(signals, 1);
  require(c.output[1] == .375f && c.values[CV::cut1] == -.25f &&
              c.values[CV::cut2] == 0,
          "independent output");
  std::cout << "Bipolar DC, gain CV, cascade, trigger tap, pitch normalization "
               "and cutoff isolation PASS\n";
  for (int sr : {44100, 48000, 96000}) {
    Engine e(sr);
    e.amp.curved = e.contour.curved = true;
    e.amp.attack = e.contour.attack = .02f;
    e.amp.release = e.contour.release = .08f;
    e.cv.trigger = {CV::fromFilterEnd, CV::unplugged};
    e.on(59);
    int loops = 0;
    for (int n = 0; n < sr; n++) {
      auto y = e.tick();
      require(y[0] == 0 && y[1] == 0 && e.amp.stage == Engine::ADSR::idle,
              "amp gate disconnected");
      if (e.contour.value == 1)
        loops++;
    }
    require(loops == 10, "self-loop frequency");
    e.cv.trigger = {CV::keys, CV::fromL};
    e.external[0] = .28f;
    e.tick();
    require(e.contour.stage == Engine::ADSR::rise && e.amp.value == 0,
            "held note reconnect");
    e.external[0] = .30f;
    e.tick();
    e.off(59);
    for (int i = 0; i < sr / 4; i++)
      e.tick();
    require(e.amp.stage == Engine::ADSR::hold &&
                e.contour.stage == Engine::ADSR::idle,
            "independent release");
    e.external[0] = 0;
    for (int i = 0; i < sr / 4; i++)
      e.tick();
    require(e.amp.stage == Engine::ADSR::idle, "external off");
    e.cv.trigger = {CV::keys, CV::fromFilterEnd};
    e.on(60);
    e.tick();
    require(e.amp.value == 0, "cross gate premature");
    e.off(60);
    for (int i = 0; i < sr / 10; i++)
      e.tick();
    require(e.amp.value > .9f, "cross gate missing");
    e.cv.trigger = {CV::keys, CV::fromAmpEnd};
    loops = 0;
    for (int i = 0; i < sr; i++) {
      e.tick();
      if (e.amp.value == 1)
        loops++;
    }
    require(loops >= 9 && loops <= 10, "amp loop");
    StereoDelay delay(sr);
    float p[2]{}, late[2]{};
    for (int i = 0; i < sr / 5; i++) {
      std::array<float, 2> x{float(!i), float(!i)};
      delay.process(x, 1, .7f, 0, 50, 0, false, nullptr, {0, 25}, 0);
      for (int j = 0; j < 2; j++) {
        if (i > 0 && x[j] > .001f && p[j] == 0)
          p[j] = 1000.f * i / sr;
        if (i > sr * .093f)
          late[j] = std::max(late[j], std::abs(x[j]));
      }
    }
    require(std::abs(p[0] - 50) < .05 && std::abs(p[1] - 75) < .05,
            "time modulation");
    require(late[0] > .001f && late[1] < 1e-6, "feedback split");
    std::cout << sr
              << " Hz independent triggers, two loops, end gates, external "
                 "thresholds, delay time and feedback isolation PASS\n";
  }
}
