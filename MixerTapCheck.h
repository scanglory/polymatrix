#pragma once
#include <fstream>

// Capture actual VST3 output buses. The second triangle is deliberately
// detuned from a pure fifth to exercise different phase relationships.
inline void mixerTapCheck(AudioPluginFormatManager &manager,
                          const PluginDescription &desc, bool early = false, bool custom = false,
                          bool stacks = false) {
  for (int rate : {48000, 96000}) {
    auto folder = File::getCurrentWorkingDirectory().getChildFile(
        (custom ? "build/curve-taps/" : early ? "build/early-taps/" : "build/mixer-taps/") + String(rate));
    check(folder.createDirectory().wasOk(), "mixer tap directory");
    const char *names[]{"Fit", "Check", "Pair", "Cross", "Between", "Trio", "Quartet"};
    // Clock marks on the physical knobs. Zero means disconnected.
    constexpr int levels[][4] = {{11,11,11,0}, {17,13,15,0}, {17,17,17,0},
                                {11,11,11,11}, {13,17,11,15}, {17,17,17,17}};
    for (int pass = stacks ? 5 : 0; pass < (stacks ? 7 : 5); ++pass) {
      const int block = pass % 2 ? 127 : 512;
      const int count = stacks ? 3 : pass == 4 ? 4 : 5;
      for (int k = 1; k <= count; ++k) {
        const int mark = 7 + 2*k + (pass == 4);
        String error;
        auto p = manager.createPluginInstance(desc, rate, block, error);
        check(p != nullptr, "mixer tap instance");
        auto layout = p->getBusesLayout();
        for (int i = 1; i < layout.outputBuses.size(); ++i)
          layout.outputBuses.getReference(i) =
              (i == 1 || i == 5 || (stacks && i == 2)) ? AudioChannelSet::stereo()
                                 : AudioChannelSet::disabled();
        int channels = stacks ? 8 : 6;
        check(p->setBusesLayout(layout) && p->getTotalNumOutputChannels() == channels,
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
        if (stacks) {
          const auto &marks = levels[3*(pass-5)+k-1];
          for (int i = 0; i < 4; ++i)
            set("Osc " + String(i+1) + " level", std::max(0, marks[i]-7) / 10.f);
          set("Osc 3 tune", (1200.f + 361.f) / 2400.f);
          set("Osc 4 tune", (1200.f + 1065.f) / 2400.f);
        }
        std::vector<float> result;
        int skip = rate / 2 + 173 * pass + 71 * k;
        const int total = skip + rate * 2;
        result.reserve(rate * 2 * (channels-3));
        for (int n = 0; n < total; n += block) {
          AudioBuffer<float> b(channels, std::min(block, total - n));
          b.clear();
          MidiBuffer m;
          if (!n)
            m.addEvent(MidiMessage::noteOn(1, 57, .8f), 0);
          p->processBlock(b, m);
          for (int i = std::max(0, skip-n); i < b.getNumSamples(); ++i) {
            check(b.getSample(channels-2,i) == b.getSample(channels-1,i), "mono mixer tap");
            for (int ch = 2; ch < channels-2; ++ch) {
              if (pass == 5 && ch == 5) continue;
              result.push_back(b.getSample(ch,i));
            }
            result.push_back(b.getSample(channels-2,i));
          }
        }
        p->releaseResources();
        auto file = folder.getChildFile(String(names[pass]) + "-" +
            String(stacks ? k : mark).paddedLeft('0',2) + ".f32");
        std::ofstream out(file.getFullPathName().toStdString(),std::ios::binary);
        check(bool(out.write(reinterpret_cast<const char *>(result.data()),
                             result.size()*sizeof(float))), "write taps");
      }
      std::cout << rate << " Hz " << names[pass] << " " << count << " VST3 captures"
                << std::endl;
    }
  }
}

// One coherent high sine. Use the mixer bus to isolate foldback upstream
// of resonance and the second nonlinear stage in the ladder filter.
inline void driveTapCheck(AudioPluginFormatManager &manager,const PluginDescription &desc) {
  auto dest=File::getCurrentWorkingDirectory().getChildFile("build/drive-taps");
  check(dest.createDirectory().wasOk(),"drive tap folder");
  for(int rate : {44100,48000,96000}) {
    for(int curve : {0,1}) for(int hq : {0,1}) {
      MemoryBlock state;
      std::vector<float> first;
      for(int size : {127,512}) {
        String err;
        auto p=manager.createPluginInstance(desc,rate,size,err);
        check(bool(p),"drive host");
        auto layout=p->getBusesLayout();
        for(int i=1;i<layout.outputBuses.size();++i)
          layout.outputBuses.getReference(i)=i==5 ? AudioChannelSet::stereo() : AudioChannelSet::disabled();
        check(p->setBusesLayout(layout) && p->getTotalNumOutputChannels()==4,"drive bus");
        p->setRateAndBufferSizeDetails(rate,size);
        p->prepareToPlay(rate,size);
        if(size==127) {
          auto set=[&](String name,float normalized) {
            for(auto *param:p->getParameters())
              if(param->getName(64)==name) {
                param->setValueNotifyingHost(normalized);
                return;
              }
            throw std::runtime_error(name.toStdString());
          };
          set("Voice mode",0);
          set("Wave",.75f);
          set("Detune",0);
          set("Drive",(7.f-.1f)/7.9f);
          set("Mixer curve",float(curve));
          set("HQ drive",float(hq));
          for(int i=2;i<=4;++i) set("Osc "+String(i)+" level",0);
          p->getStateInformation(state);
        } else p->setStateInformation(state.getData(),int(state.getSize()));
        std::vector<float> samples;
        int skip=rate/4;
        for(int at=0;at<rate+skip;at+=size) {
          AudioBuffer<float> block(4,std::min(size,rate+skip-at));
          block.clear();
          MidiBuffer midi;
          if(!at) midi.addEvent(MidiMessage::noteOn(1,117,.8f),0);
          p->processBlock(block,midi);
          for(int i=std::max(0,skip-at);i<block.getNumSamples();++i) {
            check(block.getSample(2,i)==block.getSample(3,i),"drive tap mono");
            samples.push_back(block.getSample(2,i));
          }
        }
        if(size==127) first=samples;
        else check(samples==first,"drive state or block dependence");
      }
      auto file=dest.getChildFile(String(rate)+"-"+String(curve)+"-"+String(hq)+".f32");
      check(file.replaceWithData(first.data(),first.size()*sizeof(float)),"drive capture");
    }
    std::cout<<rate<<" Hz mixer tap 7040 Hz, both curves, HQ on/off, 127/512 state replay identical PASS"<<std::endl;
  }
}
