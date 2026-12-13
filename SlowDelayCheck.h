#pragma once
// Exercise VST3 host tempo delivery independently of the Arp clock.
inline void slowDelayCheck(AudioPluginFormatManager &manager,
                           const PluginDescription &desc) {
  struct SlowClock final : AudioPlayHead {
    Optional<PositionInfo> getPosition() const override {
      PositionInfo info;
      info.setBpm(60.);
      info.setIsPlaying(true);
      return info;
    }
  } clock;
  constexpr int rate = 48000;
  for (int block : {127, 512}) {
    for (int mode : {0, 1, 2}) {
      String error;
      auto p = manager.createPluginInstance(desc, rate, block, error);
      check(p != nullptr, "slow delay instance");
      p->setPlayHead(&clock);
      p->setRateAndBufferSizeDetails(rate, block);
      p->prepareToPlay(rate, block);
      auto set = [&](String name, float value) {
        for (auto *x : p->getParameters())
          if (x->getName(64) == name) {
            x->setValueNotifyingHost(value);
            return;
          }
        throw std::runtime_error(name.toStdString());
      };
      set("Clock", 1);           // dotted quarter
      set("Left division", .5f); // eighth
      set("Delay source", 0);
      set("Long delay", mode == 1 ? 1.f : 0.f);
      set("Independent delay tap", mode == 2 ? 1.f : 0.f); // default 120 BPM
      set("Delay circuit", .5f);
      set("Delay", 1);
      set("Delay motion", 0);
      set("Feedback", 0);
      std::array<int, 2> hit{-1, -1};
      AudioBuffer<float> b(2, block);
      for (int start = 0; start < rate * 2; start += block) {
        MidiBuffer m;
        if (!start)
          m.addEvent(MidiMessage::noteOn(1, 60, .9f), 0);
        b.clear();
        p->processBlock(b, m);
        for (int ch = 0; ch < 2; ++ch)
          for (int j = 0; j < block && hit[ch] < 0; ++j)
            if (std::abs(b.getSample(ch, j)) > 1.e-6f)
              hit[ch] = start + j;
      }
      p->releaseResources();
      p->setPlayHead(nullptr);
      std::cout << "60 BPM host, block " << block << ", "
                << (mode == 0   ? "normal"
                    : mode == 1 ? "long"
                                : "120 BPM tap")
                << " wet L/R samples " << hit[0] << " " << hit[1] << std::endl;
      check(std::abs(hit[0] - (mode == 2 ? 12000 : 24000)) < 144 &&
                std::abs(hit[1] - (mode == 0   ? 37440
                                   : mode == 1 ? 72000
                                               : 36000)) < 144,
            "slow host wet timing");
    }
  }
  std::cout << "Slow host cap, long delay and local tempo override PASS"
            << std::endl;
}
