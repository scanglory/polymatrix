#pragma once
#include <fstream>

// Capture actual VST3 output buses. The second triangle is deliberately
// detuned from a pure fifth to exercise different phase relationships.
inline void mixerTapCheck(AudioPluginFormatManager &manager,
                          const PluginDescription &desc, bool early = false, bool custom = false) {
  for (int rate : {48000, 96000}) {
    auto folder = File::getCurrentWorkingDirectory().getChildFile(
        (custom ? "build/curve-taps/" : early ? "build/early-taps/" : "build/mixer-taps/") + String(rate));
    check(folder.createDirectory().wasOk(), "mixer tap directory");
    const char *names[]{"Fit", "Check", "Pair", "Cross", "Between"};
    for (int pass = 0; pass < 5; ++pass) {
      const int block = pass % 2 ? 127 : 512;
      const int count = pass == 4 ? 4 : 5;
      for (int k = 1; k <= count; ++k) {
        const int mark = 7 + 2*k + (pass == 4);
        String error;
        auto p = manager.createPluginInstance(desc, rate, block, error);
        check(p != nullptr, "mixer tap instance");
        auto layout = p->getBusesLayout();
        for (int i = 1; i < layout.outputBuses.size(); ++i)
          layout.outputBuses.getReference(i) =
              (i == 1 || i == 5) ? AudioChannelSet::stereo()
                                 : AudioChannelSet::disabled();
        check(p->setBusesLayout(layout) && p->getTotalNumOutputChannels() == 6,
              "oscillator and mixer buses");
        p->setRateAndBufferSizeDetails(rate, block);
        p->prepareToPlay(rate, block);
        auto set = [&](String name, float normalized) {
          for (auto *param : p->getParameters())
            if (param->getName(64) == name) {
              param->setValueNotifyingHost(normalized);
              return;
            }
          throw std::runtime_error(name.toStdString());
        };
        set("Voice mode", 0);
        set("Wave", .5f);
        set("Amp sustain", 1);
        set("Detune", 0);
        set("Mixer curve", 1);
        if (early) set("Mixer taper", .04f); // 1 + 3 * .04 = 1.12
        if (custom) {
          set("Mixer negative limit", (.29f-.15f)/1.05f);
          set("Mixer positive limit", (.61f-.15f)/1.05f);
          set("Mixer knee", (.58f-.25f)/.70f);
        }
        set("Osc 1 level", (mark - 7) / 10.f);
        set("Osc 2 level", pass == 2 ? k / 5.f : pass == 3 ? (6-k) / 5.f : 0.f);
        set("Osc 2 tune", (1200.f + 738.f) / 2400.f);
        set("Osc 3 level", 0);
        set("Osc 4 level", 0);
        std::vector<float> result;
        int skip = rate / 2 + 173 * pass + 71 * k;
        const int total = skip + rate * 2;
        result.reserve(rate * 6);
        for (int n = 0; n < total; n += block) {
          AudioBuffer<float> b(6, std::min(block, total - n));
          b.clear();
          MidiBuffer m;
          if (!n)
            m.addEvent(MidiMessage::noteOn(1, 57, .8f), 0);
          p->processBlock(b, m);
          for (int i = std::max(0, skip-n); i < b.getNumSamples(); ++i) {
            check(b.getSample(4,i) == b.getSample(5,i), "mono mixer tap");
            for (int ch : {2,3,4})
              result.push_back(b.getSample(ch,i));
          }
        }
        p->releaseResources();
        auto file = folder.getChildFile(String(names[pass]) + "-" +
            String(mark).paddedLeft('0',2) + ".f32");
        std::ofstream out(file.getFullPathName().toStdString(),std::ios::binary);
        check(bool(out.write(reinterpret_cast<const char *>(result.data()),
                             result.size()*sizeof(float))), "write taps");
      }
      std::cout << rate << " Hz " << names[pass] << " " << count << " VST3 captures"
                << std::endl;
    }
  }
}
