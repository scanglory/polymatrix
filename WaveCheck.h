#pragma once

inline void waveCheck(AudioPluginFormatManager &manager,
                      const PluginDescription &desc) {
  for (int rate : {44100, 48000, 96000}) {
    for (int block : {127, 512}) {
      String error;
      auto p = manager.createPluginInstance(desc, rate, block, error);
      check(p != nullptr, "wave instance");
      auto layout = p->getBusesLayout();
      for (int i = 1; i < layout.outputBuses.size(); ++i)
        layout.outputBuses.getReference(i) =
            i <= 2 ? AudioChannelSet::stereo() : AudioChannelSet::disabled();
      check(p->setBusesLayout(layout) && p->getTotalNumOutputChannels() == 6,
            "wave pairs");
      p->setRateAndBufferSizeDetails(rate, block);
      p->prepareToPlay(rate, block);
      auto param = [&](String name) {
        for (auto *x : p->getParameters())
          if (x->getName(64) == name)
            return x;
        throw std::runtime_error(name.toStdString());
      };
      auto *free = param("Free wave outputs");
      check(free->getValue() == 0, "free waves default");
      param("Detune")->setValueNotifyingHost(0);
      param("Voice mode")->setValueNotifyingHost(0);
      param("Release")->setValueNotifyingHost(0);
      param("Wave")->setValueNotifyingHost(.75f);
      for (int i = 0; i < 4; ++i) {
        String prefix = "Osc " + String(i + 1);
        param(prefix + " level")->setValueNotifyingHost(0);
        param(prefix + " range")->setValueNotifyingHost((1.f + i) / 4);
      }
      for (int pass = 0; pass < 5; ++pass) {
        free->setValueNotifyingHost(pass >= 1 && pass <= 3 ? 1 : 0);
        std::array<int, 4> crossings{};
        std::array<float, 4> previous{}, peak{};
        for (int n = 0; n < rate / 2; n += block) {
          AudioBuffer<float> b(6, block);
          b.clear();
          MidiBuffer m;
          if (!n && pass == 2)
            m.addEvent(MidiMessage::noteOn(1, 57, .9f), 0);
          if (!n && pass == 3)
            m.addEvent(MidiMessage::noteOff(1, 57), 0);
          p->processBlock(b, m);
          for (int i = 0; i < block && n + i < rate / 2; ++i) {
            if (n + i < rate / 4)
              continue;
            for (int ch = 0; ch < 2; ++ch)
              check(std::abs(b.getSample(ch, i)) < 1.e-6,
                    "waves leaked to stereo");
            for (int j = 0; j < 4; ++j) {
              float x = b.getSample(j + 2, i);
              check(std::isfinite(x), "wave finite");
              if (x >= 0 && previous[j] < 0)
                ++crossings[j];
              previous[j] = x;
              peak[j] = std::max(peak[j], std::abs(x));
            }
          }
        }
        for (int i = 0; i < 4; ++i) {
          if (pass == 0 || pass == 4)
            check(peak[i] < 1.e-6, "gated wave");
          else {
            check(peak[i] > .24f && peak[i] < .26f, "free level");
            check(std::abs(4 * crossings[i] - ((pass == 1 ? 220 : 110) << i)) <=
                      5,
                  "wave pitch order");
          }
        }
      }
      p->releaseResources();
      std::cout << rate << " / " << block
                << " gated default, free pairs before key and after release, "
                   "octave order, silent master PASS"
                << std::endl;
    }
  }
}
