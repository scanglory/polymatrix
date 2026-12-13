#include "Engine.h"
#include <cassert>
#include <iostream>
#include <vector>

int main() {
  for (int sr : {44100, 48000, 96000}) {
    int cases = 0;
    for (int output : PulseClock::resolutions) {
      if (!output)
        continue;
      for (int input : PulseClock::resolutions) {
        // Single-step input uses sixteenth notes. Round the input period
        // once to keep the external train exact on the sample grid.
        int div = input ? input : 4;
        int period = int(std::round(sr * 60. / (137 * div)));
        int quarter = period * div;
        ClockOutput out;
        out.ppqn = output;
        out.continuous = true;
        bool prior = false;
        int seen = 0;
        for (int t = 0; t < 4 * quarter; ++t) {
          out.tick(sr, 2., false, false, 1, input, t % period == 0, .25);
          if (t >= 2 * quarter && out.high && !prior) {
            double expected = 2 * quarter + double(quarter) * seen / output;
            assert(std::abs(t - expected) <= 1.001);
            ++seen;
          }
          prior = out.high;
        }
        assert(seen == 2 * output);
        for (int i=0;i<3*period;++i) {
          out.tick(sr,2.,false,false,1,input,false,.25);
          assert(!out.high);
        }
        ++cases;
      }
      for (double bpm : {37., 128., 299., 600., 999.}) {
        ClockOutput out;
        out.ppqn = output;
        out.continuous = true;
        bool prior = false;
        int seen = 0;
        double period = 60.*sr/(bpm*output);
        for (int n=0;n<sr;++n) {
          out.tick(sr,bpm/60.,false,false,0,0,false,.25);
          if (out.high && !prior) {
            assert(std::abs(n - seen * period) <= 1.001);
            ++seen;
          }
          prior=out.high;
        }
        assert(seen==int(std::ceil(bpm*output/60.)));
      }
    }
    std::cout << sr << " Hz " << cases << " external conversions, clock loss and 70 internal rate cases PASS\n";
    for (bool locked : {false,true}) {
      Engine e(sr);
      e.arp.enable(e,true);
      e.arp.lockGrid = locked;
      e.arp.stepHz = 8;
      e.arpDivision = 3;
      e.arp.swing = .6;
      e.clockOut.continuous = true;
      int start=sr/20;
      std::vector<int> pulses,steps;
      bool high=false,gate=false;
      for (int n=0;n<sr/2;++n) {
        if (n==start) e.arp.press(e,60,1.f);
        e.tick();
        if (e.clockOut.high && !high) pulses.push_back(n);
        high=e.clockOut.high;
        if (e.arp.clockGate() && !gate) steps.push_back(n);
        gate=e.arp.clockGate();
      }
      assert(pulses.size()==(locked ? 4 : 5));
      for (size_t i=1;i<pulses.size();++i)
        assert(std::abs(pulses[i]-(locked ? i*sr/8. : start+(i-1)*sr/8.))<1.01);
      assert(steps.size()==(locked ? 3 : 4));
      assert(steps[0]==(locked ? 3*sr/20 : start));
      assert(steps[1]==(locked ? sr/4 : start+3*sr/20));
      e.arp.lift(e,60);
      e.clockOut.continuous=false;
      e.tick();
      assert(!e.clockOut.high);
    }
    std::cout << sr << " Hz swing vs straight master pulses, immediate and grid starts, gated stop PASS\n";
  }
}
