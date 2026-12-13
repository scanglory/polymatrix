#include "Engine.h"
#include <iostream>
#include <stdexcept>
static void require(bool ok, const char *why) {
  if (!ok)
    throw std::runtime_error(why);
}
int main() {
  using CV = ControlVoltage;
  for(int group : {0,4}) for(int row=0;row<6;++row) for(int j=0;j<8;++j) {
    CV cv;
    CV::Inputs in{};
    in[CV::dc]=1;
    cv.atten[row]={CV::dc,0,0,-.25f};
    WavePatch patch;
    patch.connect(j,1+(row+1)%6);
    std::array<int,8> sockets{};
    sockets[group]=row+1;
    sockets[group+1]=CV::waveBase+j+1;
    cv.connectMults(sockets);
    patch.prepare(cv,1);
    patch.tick(cv,in,{});
    require(patch.used==(1u<<row) && patch.select(j,1,1)==-.25f,"mult override");
    require(patch.select((j+1)%8,.75f,1)==.75f,"other jack unchanged");
    cv.connectMults({});
    patch.prepare(cv,1);
    require(patch.used==(1u<<((row+1)%6)),"restore utility");
  }
  {
    CV cv;
    WavePatch patch;
    CV::Inputs in{};
    in[CV::dc]=1;
    cv.atten[0].amount=.75f;
    cv.atten[1].amount=-.5f;
    cv.atten[2].amount=.125f;
    int fm=CV::waveBase+1;
    cv.connectMults({1,2,fm,fm+1,1,3,fm,fm+7});
    patch.prepare(cv,1);
    patch.tick(cv,in,{});
    require(patch.select(0,0,1)==.375f,"sum unique sources across groups");
    require(patch.select(1,0,1)==.25f && patch.select(7,0,1)==.875f,"group isolation");
    cv.atten[1].amount=.75f;
    patch.prepare(cv,1);
    patch.tick(cv,in,{});
    require(patch.select(0,0,1)==1,"limit combined signal");
    cv.connectMults({fm});
    patch.prepare(cv,1);
    require(!patch.used && patch.select(0,-.5f,.25f)==1,"smooth unplug");
    for(int i=0;i<100;++i) patch.select(0,-.5f,.25f);
    require(patch.select(0,-.5f,.25f)==-.5f,"release to normal");
  }
  std::cout<<"96 mult assignments, override, deduplicated sum, saturation and smooth unplug PASS\n";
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
      if (n % 47 == 0) {
        int jack=CV::waveBase+1+n%8;
        e.cv.connectMults({1,3,5,jack,2,4,6,jack});
      }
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
