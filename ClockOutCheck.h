#pragma once
// Route the optional stereo clock pair into another instance's left input.
inline void clockOutCheck(AudioPluginFormatManager &manager,
                          const PluginDescription &desc) {
  auto set = [](auto &p, String name, float value) {
    for (auto *param : p->getParameters())
      if (param->getName(64) == name) {
        param->setValueNotifyingHost(value);
        return;
      }
    throw std::runtime_error(name.toStdString());
  };
  for (int sr : {44100,48000,96000}) {
    MemoryBlock state;
    std::vector<float> prior;
    for (int block : {127,512}) {
      auto create = [&](bool master) {
        String error;
        auto p = manager.createPluginInstance(desc, sr, block, error);
        check(p != nullptr,"clock output instance");
        auto layout = p->getBusesLayout();
        check(layout.outputBuses.size()==8,"clock output bus count");
        for (int i=1;i<8;++i)
          layout.outputBuses.getReference(i) = master && i==7
              ? AudioChannelSet::stereo() : AudioChannelSet::disabled();
        if (!master)
          layout.inputBuses.getReference(0)=AudioChannelSet::stereo();
        check(p->setBusesLayout(layout),"clock output layout");
        check(p->getTotalNumOutputChannels()==(master?4:2),"clock output channels");
        p->setRateAndBufferSizeDetails(sr,block);
        p->prepareToPlay(sr,block);
        return p;
      };
      auto master=create(true), follower=create(false);
      if (!state.getSize()) {
        set(master,"Always send clock",1);
        set(master,"Clock output pulses",12.f/13); // 24 PPQN
        set(master,"Tapped tempo",128.f/300);
        set(master,"Division",1.f/6); // eighth of a quarter
        set(master,"Swing",1);
        set(master,"Lock keys to grid",1);
        master->getStateInformation(state);
      } else
        master->setStateInformation(state.getData(),int(state.getSize()));
      set(follower,"Arpeggiator",1);
      set(follower,"Step clock",.5f);
      set(follower,"Clock input pulses",13.f/14);
      set(follower,"Division",.5f);
      set(follower,"Attack",0);
      set(follower,"Release",0);
      set(follower,"Arp gate",.22f);
      const double quarter=sr*60./128;
      int pulses=0;
      std::vector<float> audio;
      bool last=false;
      for (int n=0;n<sr;n+=block) {
        AudioBuffer<float> x(4,block),y(2,block);
        x.clear();
        y.clear();
        MidiBuffer midi;
        if (n>=sr/2 && n-block<sr/2)
          set(master,"Division",1.f);
        master->processBlock(x,midi);
        check((x.getMagnitude(0,0,block)<1.e-7f &&
              x.getMagnitude(1,0,block)<1.e-7f),"clock leaked into main");
        for (int i=0;i<block;++i) {
          float v=x.getSample(2,i);
          check(v==x.getSample(3,i) && (v==.8f || v==0.f),"clock pair mismatch");
          if (v && !last) {
            check(std::abs(n+i-pulses*quarter/24)<1.01,"output timing");
            ++pulses;
          }
          last=v!=0;
          y.setSample(0,i,v);
        }
        if (!n)
          midi.addEvent(MidiMessage::noteOn(1,57,.9f),0);
        follower->processBlock(y,midi);
        audio.insert(audio.end(),y.getReadPointer(0),y.getReadPointer(0)+block);
      }
      check(pulses>=51 && pulses<=52,"output pulse count");
      audio.resize(sr);
      for(int step=0;step<8;step++) {
        auto peak=[&](double offset) {
          float max=0;
          for (int i=int((step+offset)*quarter/4);
               i<int((step+offset+.1)*quarter/4);++i)
            max=std::max(max,std::abs(audio[i]));
          return max;
        };
        check(peak(.1)>.001f && peak(.85)<.0002f,"follower gate");
      }
      if (!prior.empty())
        check(audio==prior,"clock recall and block invariant");
      prior=audio;
    }
    std::cout << sr << " Hz silent master, sparse Clock Out at 24 PPQN, straight tempo through swing and division changes, 8 follower gates and 127/512 recall PASS" << std::endl;
  }
}
