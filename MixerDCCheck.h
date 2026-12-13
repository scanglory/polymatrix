#pragma once
// Verify raw mixer bias separately from the listening path, with no speakers.
inline void mixerDCCheck(AudioPluginFormatManager &manager,
                         const PluginDescription &desc) {
  for (int rate : {44100, 48000, 96000}) {
    for (int block : {127, 512}) {
      String error;
      auto p = manager.createPluginInstance(desc, rate, block, error);
      check(p != nullptr, "DC instance");
      auto layout = p->getBusesLayout();
      for (int i = 1; i < layout.outputBuses.size(); ++i)
        layout.outputBuses.getReference(i) =
            i == 5 ? AudioChannelSet::stereo() : AudioChannelSet::disabled();
      check(p->setBusesLayout(layout) && p->getTotalNumOutputChannels() == 4,
            "DC tap layout");
      p->setRateAndBufferSizeDetails(rate, block);
      p->prepareToPlay(rate, block);
      auto param = [&](String name) {
        for (auto *x : p->getParameters())
          if (x->getName(64) == name)
            return x;
        throw std::runtime_error(name.toStdString());
      };
      auto set = [&](String name, float x) {
        param(name)->setValueNotifyingHost(x);
      };
      check(param("Mixer DC coupling")->getValue() == 0, "DC opt-in");
      set("Voice mode", 0);
      set("Amp sustain", 1);
      set("Utility oversampling", block == 127 ? 1 : 0);
      set("Osc 1 level", 1);
      for (int i = 2; i <= 4; ++i)
        set("Osc " + String(i) + " level", 0);
      set("Attenuator 1 input", 0);
      set("Attenuator 1 amount", .875f);
      set("Attenuator 1 audio out", 1.f / 11);
      bool start = true;
      float maxMaster = 0, step = 0, last = 0;
      auto measure = [&] {
        double mean = 0;
        int count = 0;
        for (int n = 0; n < rate / 2; n += block) {
          AudioBuffer<float> b(4, block);
          b.clear();
          MidiBuffer m;
          if (start)
            m.addEvent(MidiMessage::noteOn(1, 57, .9f), 0);
          start = false;
          p->processBlock(b, m);
          for (int i = 0; i < block; ++i) {
            float tap = b.getSample(2, i) * 4;
            check(std::isfinite(tap) && tap == 4 * b.getSample(3, i),
                  "DC tap symmetry");
            step = std::max(step, std::abs(tap - last));
            last = tap;
            if (n + i < rate * .45)
              continue;
            for (int ch = 0; ch < 2; ++ch) {
              float x = b.getSample(ch, i);
              check(std::isfinite(x), "nonfinite DC master");
              maxMaster = std::max(maxMaster, std::abs(x));
            }
            mean += tap;
            ++count;
          }
        }
        return mean / count;
      };
      double ac = measure();
      // First contact with an already patched DC source excites the AC filter.
      // Measure live switching after that startup transient has settled.
      const float startup = step;
      step = 0;
      set("Mixer DC coupling", 1);
      double pos = measure();
      set("Attenuator 1 amount", .125f);
      double neg = measure();
      set("Mixer curve", 1);
      double clipped = measure();
      set("Mixer DC coupling", 0);
      double off = measure();
      std::cout << rate << " Hz / " << block << " raw tap AC " << ac << " DC "
                << pos << " " << neg << " asymmetric " << clipped << " off "
                << off << " master peak after settling " << maxMaster
                << " startup step " << startup << " max live step " << step
                << std::endl;
      check(std::abs(ac) < .0001 && std::abs(off) < .0001, "AC rejection");
      check(std::abs(pos - std::tanh(.34 * .75)) < .0001 &&
                std::abs(neg + pos) < .0001,
            "bipolar DC");
      check(clipped < -.39 && clipped > -.401, "asymmetric lower rail");
      check(maxMaster < .0001 && step < .01, "master rejection or switching");
      p->releaseResources();
    }
  }
  std::cout << "Raw bias, polarity, saturation, stereo DC rejection and live "
               "coupling switches PASS"
            << std::endl;
}
