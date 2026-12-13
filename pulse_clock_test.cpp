#include "Engine.h"
#include <cassert>
#include <iostream>

int main() {
  for (int rate : {44100, 48000, 96000}) {
    int cases = 0;
    for (int ppqn : PulseClock::resolutions) {
      if (!ppqn)
        continue;
      for (int division = 1; division <= 6; ++division) {
        for (double swing : {.5, .63}) {
          PulseClock clock;
          clock.select(1, ppqn);
          const double beats = Engine::arpDurations[division];
          // Integer pulse spacing isolates the interpolation from source
          // jitter.
          const int interval = int(std::round(rate * 60. / (137 * ppqn)));
          const int quarter = interval * ppqn;
          int seen = 0;
          for (int i = 0; i < 4 * quarter; ++i) {
            bool tick = clock.tick(i % interval == 0, rate, beats, swing);
            if (i < 2 * quarter || !tick)
              continue;
            double target =
                2 * quarter +
                quarter * beats * (seen + (seen % 2 ? 2 * swing - 1 : 0));
            assert(std::abs(i - target) < 1.001);
            ++seen;
          }
          assert(seen == std::round(2 / beats));
          assert(std::abs(clock.quarterMs(rate) - 1000. * quarter / rate) <
                 .001);
          for (int i = 0; i <= 2 * interval; ++i)
            assert(!clock.tick(false, rate, beats, swing));
          assert(!clock.armed && clock.hz == 0);
          ++cases;
        }
      }
    }
    std::cout
        << rate << " Hz " << cases
        << " PPQN, division and swing combinations within one sample PASS\n";
    // Actual DAW timing at 128 BPM alternates adjacent integer pulse lengths.
    // Run 16 bars and measure against the exact fractional tempo, including
    // swing phases that fall between pulses.
    double worst = 0;
    for (int resolution : {4, 12, 24, 48}) {
      PulseClock clock;
      clock.select(1, resolution);
      const double q = rate * 60. / 128;
      int pulses = 0, steps = 0;
      for (int i = 0; i < 64 * q; ++i) {
        bool rising = i == std::round(pulses * q / resolution);
        if (rising)
          ++pulses;
        if (clock.tick(rising, rate, 1. / 3, .56)) {
          double expected = (steps + (steps % 2 ? .12 : 0)) * q / 3;
          worst = std::max(worst, std::abs(i - expected));
          ++steps;
        }
      }
      assert(steps == 192);
    }
    assert(worst < 2.5);
    std::cout << rate << " Hz 16 bars at 128 BPM, 4/12/24/48 PPQN, "
              << "192 triplet steps each, maximum error " << worst
              << " samples PASS\n";
    Engine e(rate);
    e.stepInput = 2;
    e.clockPPQN = 24;
    e.arpDivision = 3;
    e.delayClock.source = 1;
    e.delayClock.division = 5;
    e.delayClock.quarter = 700;
    e.arp.enable(e, true);
    e.arp.press(e, 48, .8f);
    e.arp.press(e, 60, .8f);
    const int pulse = rate / 48;
    for (int i = 0; i < 36 * pulse; ++i) {
      e.external = {float(i % 113 < 40), float(i % pulse < 27)};
      e.tick();
      if (i % (6 * pulse) == 0)
        assert(e.arp.sounding == ((i / (6 * pulse)) % 2 ? 60 : 48));
      if (i % (6 * pulse) == 5 * pulse)
        assert(e.arp.sounding < 0);
    }
    assert(std::abs(e.delayClock.base[1] - 24000. * pulse / rate) < .01);
    e.cv.values[ControlVoltage::arpRate] = -.4f;
    assert(e.externalBeats() == .5);
    e.clockPPQN = 0;
    e.external = {};
    e.tick();
    assert(e.delayClock.base[1] == 700);
    assert(!e.pulseClock.period && e.arp.sounding < 0);
    std::cout << rate
              << " Hz R pulse, gate timing, pitch order, CV division, Arp "
                 "delay and mode reset PASS\n";
  }
}
