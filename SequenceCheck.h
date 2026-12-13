// Compiled only by PluginCheck, alongside the native processor and editor.
static void checkPanelSelectors(Editor &ui) {
  struct GestureLog final : AudioProcessorParameter::Listener {
    AudioProcessorParameter &parameter;
    String events;
    explicit GestureLog(AudioProcessorParameter &p) : parameter(p) { parameter.addListener(this); }
    ~GestureLog() override { parameter.removeListener(this); }
    void parameterValueChanged(int,float) override { events += "V"; }
    void parameterGestureChanged(int,bool start) override { events += start ? "B" : "E"; }
  };
  auto &front=ui.front;
  auto check=[&](String id, ComboBox &detail, int count) {
    auto require=[&](bool ok) {
      if(!ok) throw std::runtime_error("front selector regression: "+id.toStdString());
    };
    auto *param=front.s.state.getParameter(id);
    require(param && param->getNumSteps()==count && detail.getNumItems()==count);
    GestureLog log(*param);
    PanelDial *dial=nullptr;
    InstrumentPanel::Selector *bank=nullptr;
    for(auto *d:front.dials) if(d->getName()==id) dial=d;
    for(auto *b:front.selectors) if(b->getName()==id) bank=b;
    require((dial!=nullptr)==(count>3) && (bank!=nullptr)==(count==3));
    if(dial) {
      require(dial->detents==count && dial->getInterval()==1 && dial->getWantsKeyboardFocus());
      require(dial->getMinimum()==0 && dial->getMaximum()==count-1);
    } else {
      for(int i=0;i<count;++i) {
        auto &key=bank->keys[i];
        require(key.getRadioGroupId()!=0 && key.getClickingTogglesState() && key.getWantsKeyboardFocus());
        require(key.getTooltip().contains(detail.getItemText(i)) && key.getTitle()==key.getTooltip());
        require(bank->getComponentAt(key.getBounds().getCentre())==&key);
      }
    }
    auto verify=[&](int i) {
      require(front.raw(id)==i && detail.getSelectedItemIndex()==i);
      if(dial) {
        require(dial->getValue()==i && dial->getTextFromValue(i)==detail.getItemText(i));
      } else {
        for(int j=0;j<count;++j) require(bank->keys[j].getToggleState()==(i==j));
      }
    };
    const int initial=roundToInt(param->convertFrom0to1(param->getDefaultValue()));
    verify(initial);
    for(int i=count-1;i>=0;--i) {
      param->setValueNotifyingHost(param->convertTo0to1(float(i)));
      verify(i);
    }
    for(int i=1;i<count;++i) {
      log.events.clear();
      if(dial) require(dial->keyPressed(KeyPress(KeyPress::upKey)));
      else bank->keys[i].setToggleState(true,sendNotificationSync);
      verify(i);
      require(log.events=="BVE");
    }
    if(dial) {
      log.events.clear();
      require(dial->keyPressed(KeyPress(KeyPress::rightKey)) && log.events.isEmpty());
      require(dial->keyPressed(KeyPress(KeyPress::leftKey)));
      verify(count-2);
      log.events.clear();
      const auto point=dial->getLocalBounds().getCentre().toFloat();
      dial->mouseDoubleClick(MouseEvent(Desktop::getInstance().getMainMouseSource(),point,
          ModifierKeys(ModifierKeys::leftButtonModifier),1,0,0,0,0,dial,dial,
          Time(),point,Time(),2,false));
      require(log.events=="BVE");
    } else {
      log.events.clear();
      bank->keys[count-1].onClick();
      require(log.events.isEmpty());
      bank->keys[0].setToggleState(true,sendNotificationSync);
      require(log.events=="BVE");
      verify(0);
      param->setValueNotifyingHost(param->getDefaultValue());
    }
    verify(initial);
    for(int i=0;i<count;++i) {
      detail.setSelectedItemIndex(i,sendNotificationSync);
      verify(i);
    }
    detail.setSelectedItemIndex((initial+1)%count,sendNotificationSync);
    param->setValueNotifyingHost(param->getDefaultValue());
    verify(initial);
  };
  for(int i=0;i<4;++i) {
    check(osc(i)+"Shape",ui.controls.choices[i*2],6);
    check(osc(i)+"Range",ui.controls.choices[i*2+1],5);
  }
  check("arpOrder",ui.arpPanel.menus[0],3);
  check("arpOct",ui.arpPanel.menus[1],3);
  check("vca",ui.routing.menus[2],3);
  check("voices",ui.voices,3);
  std::cout<<"Eight oscillator dials and four switch banks, gestures, detail, host and reset PASS"<<std::endl;
}

void checkSequenceEditor() {
  auto require = [](bool ok) {
    if (!ok)
      throw std::runtime_error("sequence regression");
  };
  {
    Instrument synth;
    synth.prepareToPlay(48000,128);
    synth.state.getParameter("sendWheels")->setValueNotifyingHost(1.f);
    AudioBuffer<float> audio(2,128);
    MidiBuffer midi;
    auto process = [&] {
      audio.clear();
      synth.processBlock(audio,midi);
    };
    process();
    midi.clear();
    midi.addEvent(MidiMessage::pitchWheel(2,12288),3);
    midi.addEvent(MidiMessage::controllerEvent(2,1,95),5);
    midi.addEvent(MidiMessage::controllerEvent(2,11,90),7);
    midi.addEvent(MidiMessage::channelPressureChange(2,83),9);
    midi.addEvent(MidiMessage::controllerEvent(1,121,0),11);
    process();
    auto &e=*synth.engine;
    require(e.bendCents==100 && e.mod.wheel>.7f && e.expressionPedal>.7f && e.pressure>.6f);
    midi.clear();
    midi.addEvent(MidiMessage::controllerEvent(2,121,0),79);
    midi.addEvent(MidiMessage::controllerEvent(2,121,0),99);
    process();
    require(e.bendCents==0 && e.mod.wheel==0 && e.expressionPedal==0 && e.pressure==0);
    int bends=0, wheels=0;
    for (auto event : midi) {
      require(event.samplePosition==79);
      auto m=event.getMessage();
      if(m.isPitchWheel() && m.getPitchWheelValue()==8192) ++bends;
      if(m.isControllerOfType(1) && !m.getControllerValue()) ++wheels;
    }
    require(bends==1 && wheels==1);
    std::cout<<"CC121 channel isolation, pressure, expression and one wheel reset at sample 79 PASS"<<std::endl;
    synth.state.getParameter("voices")->setValueNotifyingHost(1.f);
    for(int policy=1;policy<=6;++policy) {
      auto *param=synth.state.getParameter("allocation");
      param->setValueNotifyingHost(param->convertTo0to1(float(policy)));
      for(int cc:{64,121}) for(int channel:{1,2}) for(int order:{-1,0,1,2}) {
        midi.clear();
        midi.addEvent(MidiMessage::controllerEvent(1,64,127),0);
        for(int key:{48,55,60,64}) {
          midi.addEvent(MidiMessage::noteOn(1,key,(uint8)96),5);
          midi.addEvent(MidiMessage::noteOff(1,key),40);
        }
        process();
        midi.clear();
        // Lift a sample before, same sample in either order, or a sample after.
        auto lift=MidiMessage::controllerEvent(1,cc,0);
        if(order<=0) midi.addEvent(lift,64+order);
        for(int key:{48,57,60,65})
          midi.addEvent(MidiMessage::noteOn(channel,key,(uint8)96),64);
        if(order>0) midi.addEvent(lift,63+order);
        process();
        std::array<int,4> pitches{};
        for(int i=0;i<4;++i) {
          require(e.voiceActive(i));
          pitches[i]=int(e.assignedPitches()[i]);
        }
        std::sort(pitches.begin(),pitches.end());
        require(pitches==std::array<int,4>{48,57,60,65});
        midi.clear();
        for(int key:{48,57,60,65})
          midi.addEvent(MidiMessage::noteOff(channel,key),12);
        process();
        require(!e.arp.keyGate());
      }
    }
    std::cout<<"96 pedal handoffs across six allocations, two channels, CC64/121 and +/- one sample PASS"<<std::endl;
  }
  {
    Instrument source;
    source.prepareToPlay(48000,128);
    Editor ui(source);
    checkPanelSelectors(ui);
    for (int i = 0; i < 3; ++i) {
      auto &front = ui.front.inputs.at(i)->box;
      auto &detail = ui.cvPanel.menus[2 + 4*i];
      require(front.getNumItems() == detail.getNumItems());
      for (int id = 1; id <= detail.getNumItems(); ++id) {
        detail.setSelectedId(id, sendNotificationSync);
        require(front.getSelectedId() == id && front.getText().isNotEmpty());
      }
      for (int id = front.getNumItems(); id > 0; --id) {
        front.setSelectedId(id, sendNotificationSync);
        require(detail.getSelectedId() == id && detail.getText().isNotEmpty());
      }
      require(source.utilityLinks[2*i]->load() == 0 && source.returns[2*i]->load() == 0);
    }
    std::cout << "Front and CV attenuator menus, both directions, all sources PASS" << std::endl;
    for (int i = 0; i < 2; ++i) {
      auto &box = ui.cvPanel.menus[i];
      require(box.getNumItems() == triggers.size() + 3);
      for (int j = 1; j <= 3; ++j) {
        box.setSelectedId(triggers.size() + j, sendNotificationSync);
        require(source.triggerRoutesIn[i]->load() == j && box.getText() == triggerRoutes[j]);
        box.setSelectedId(8+j, sendNotificationSync);
        require(source.triggerRoutesIn[i]->load() == 0 && source.utilities[i]->load() == 7+j);
      }
      box.setSelectedId(1, sendNotificationSync);
    }
    std::cout << "Both envelope menus, three routes and attenuator restore PASS" << std::endl;
    auto &clock = ui.cvPanel.signal[1];
    for (auto id : {"signal1", "clockRow1", "midiClockIn"}) {
      ui.front.set(id,1);
      ui.front.refresh();
      require(!ui.front.tap->isEnabled() && ui.arpPanel.following);
      ui.arpPanel.tapAt(1000);
      ui.arpPanel.tapAt(1500);
      require(ui.front.raw("tapBpm")==0);
      ui.front.set(id,0);
      ui.front.refresh();
      require(ui.front.tap->isEnabled() && !ui.arpPanel.following);
    }
    require(clock.getSelectedId()==1);
    for (auto *m : ui.front.menus) {
      if (m->getName() != "pitchGroup") continue;
      for (int group : {2,3,1}) {
        m->setSelectedId(group,sendNotificationSync);
        require(ui.modPanel.menus[1].getSelectedId()==group);
      }
    }
    std::cout << "External tap lockout, clock recovery and front pitch assignment PASS" << std::endl;
    auto &delay = ui.routing;
    for (int jack = 0; jack < 5; ++jack) {
      auto &box = jack == 4 ? delay.echo[1] : ui.cvPanel.signal[jack];
      int base = jack == 4 ? 5 : signalOptions(jack).size();
      require(source.clockRows[jack]->load() == 0 && box.getNumItems() == base+6);
      for (int row = 1; row <= 6; ++row) {
        box.setSelectedId(base+row, sendNotificationSync);
        require(source.clockRows[jack]->load() == row && box.getText() == waveRows[row]);
      }
      box.setSelectedId(2, sendNotificationSync);
      require(source.clockRows[jack]->load() == 0 && box.getSelectedId() == 2);
      box.setSelectedId(1, sendNotificationSync);
    }
    delay.echo[1].setSelectedId(6,sendNotificationSync);
    delay.echo[1].setSelectedId(5,sendNotificationSync);
    require(source.clockRows[4]->load() == 0 && source.delayTapActive->load() == 1);
    delay.echo[1].setSelectedId(1,sendNotificationSync);
    std::cout << "Utility clock menus, 30 routes, direct restore and tap priority PASS" << std::endl;
    require(source.bucketLine->load() == 0);
    for (int id : {4, 5, 2, 4, 3, 5, 1}) {
      delay.echo[0].setSelectedId(id, sendNotificationSync);
      require(source.bucketLine->load() == std::max(0,id-3));
      if (id <= 3)
        require(source.echo[0]->load() == id-1);
      require(delay.echo[0].getSelectedId() == id);
    }
    std::cout << "Clocked delay circuit menu and legacy selection PASS" << std::endl;
    require(source.delayTapActive->load() == 0 && source.delayBpm->load() == 120);
    const auto arpTempo = source.ar[9]->load();
    delay.tapAt(1000);
    delay.tapAt(1500);
    delay.tapAt(2300);
    require(source.delayTapActive->load() == 0);
    delay.tapAt(3100);
    require(source.delayTapActive->load() == 1 && source.delayBpm->load() == 75 &&
            source.mode[4]->load() == 5 && source.ar[9]->load() == arpTempo);
    delay.menus[4].setSelectedId(4, sendNotificationSync);
    delay.tapAt(6000);
    delay.tapAt(6400);
    require(source.delayBpm->load() == 75);
    delay.tapAt(6800);
    require(source.delayBpm->load() == 150 && source.mode[4]->load() == 3);
    delay.longDelay.setToggleState(true,sendNotificationSync);
    require(source.longDelay->load() == 1);
    delay.longDelay.setToggleState(false,sendNotificationSync);
    for (int id : {2, 3, 4, 1}) {
      delay.echo[1].setSelectedId(id, sendNotificationSync);
      require(source.delayTapActive->load() == 0 && source.echo[1]->load() == id - 1);
    }
    delay.menus[4].setSelectedId(1,sendNotificationSync);
    std::cout << "Three-tap delay, inconsistent interval, retap, division and Arp isolation PASS" << std::endl;
    require(!ui.routing.stages.getToggleState());
    require(!ui.routing.stages.getBounds().intersects(ui.routing.boost.getBounds()));
    ui.routing.stages.setToggleState(true,sendNotificationSync);
    require(source.stageSaturation->load()==1);
    source.state.getParameter("stageSaturation")->setValueNotifyingHost(0.f);
    require(!ui.routing.stages.getToggleState());
    std::cout<<"Interstage saturation default, editor and automation PASS"<<std::endl;
    require(!ui.routing.boost.getToggleState());
    for (bool enabled : {true,false}) {
      ui.routing.boost.setToggleState(enabled,sendNotificationSync);
      require(source.resonanceBoost->load()==float(enabled));
    }
    require(!ui.audioPanel.freeWaves.getToggleState());
    ui.audioPanel.freeWaves.setToggleState(true, sendNotificationSync);
    require(source.freeWaves->load()==1);
    ui.audioPanel.freeWaves.setToggleState(false, sendNotificationSync);
    for (int j=0;j<8;++j) {
      auto &box = j%2 ? ui.audioPanel.pwm[j/2] : ui.audioPanel.choices[j/2*3+1];
      int direct = j%2 ? pwmChoices.size() : fmChoices.size();
      for(int k=1;k<=6;++k) {
        box.setSelectedId(direct+k,sendNotificationSync);
        require(source.waveRowsIn[j]->load()==k && box.getText()==waveRows[k]);
      }
      box.setSelectedId(1,sendNotificationSync);
      require(source.waveRowsIn[j]->load()==0);
    }
    std::cout<<"Wave bus toggle and 48 FM/PWM utility selections PASS"<<std::endl;
    require(!ui.mixer.taper.isVisible() && source.mixerTaper->load() == 3.f);
    ui.mixer.model.setSelectedId(2, sendNotificationSync);
    require(ui.mixer.taper.isVisible());
    ui.mixer.taper.setValue(1.12, sendNotificationSync);
    require(std::abs(source.mixerTaper->load()-1.12f)<.0001f);
    ui.mixer.taper.setValue(3, sendNotificationSync);
    auto &m = ui.mixer;
    int selected = 2;
    for (auto *slider : {&m.negative, &m.positive, &m.kneePoint}) {
      m.curveControl.setSelectedId(selected, sendNotificationSync);
      require(slider->isVisible() && !m.taper.isVisible());
      const double initial = slider->getValue();
      slider->setValue(.532, sendNotificationSync);
      auto *value = selected == 2 ? source.mixNegative : selected == 3 ? source.mixPositive : source.mixKnee;
      require(std::abs(value->load()-.532f)<.0001f);
      slider->setValue(initial, sendNotificationSync);
      ++selected;
    }
    m.curveControl.setSelectedId(1, sendNotificationSync);
    require(m.taper.isVisible() && !m.kneePoint.isVisible());
    std::cout << "Mixer limit and knee selection and host automation PASS" << std::endl;
    ui.mixer.model.setSelectedId(1, sendNotificationSync);
    require(!ui.mixer.taper.isVisible());
    std::cout << "Asymmetric mixer taper visibility and host value PASS" << std::endl;
    require(!m.organic.getToggleState() && !m.organic.getBounds().intersects(m.expand.getBounds()));
    m.organic.setToggleState(true,sendNotificationSync);
    require(source.organicDrift->load()==1);
    source.state.getParameter("organicDrift")->setValueNotifyingHost(0.f);
    require(!m.organic.getToggleState());
    std::cout<<"Organic drift editor, default and automation PASS"<<std::endl;
    require(!m.hqDrive.getToggleState() && !m.hqDrive.getBounds().intersects(m.offset.getBounds()));
    m.hqDrive.setToggleState(true,sendNotificationSync);
    require(source.hqDrive->load()==1);
    source.state.getParameter("hqDrive")->setValueNotifyingHost(0.f);
    require(!m.hqDrive.getToggleState());
    std::cout<<"HQ drive editor, default and automation PASS"<<std::endl;
    require(!ui.mixer.coupling.getToggleState());
    for (bool on : {true, false}) {
      ui.mixer.coupling.setToggleState(on, sendNotificationSync);
      require(source.mixerDC->load() == float(on));
    }
    require(!ui.jackPanel.wheels.getToggleState());
    ui.jackPanel.wheels.setToggleState(true, sendNotificationSync);
    require(source.sendWheels->load() == 1);
    auto &menu=ui.modPanel.response;
    require(menu.getText()=="Linear");
    for(int i=4;i>=1;--i){
      menu.setSelectedId(i, sendNotificationSync);
      require(source.velocityCurve->load()==i-1);
    }
    menu.setSelectedId(3, sendNotificationSync);
    source.sequences.recording.store(0);
    MidiBuffer messages;
    AudioBuffer<float> audio(2,128);
    messages.addEvent(MidiMessage::noteOn(1,52,uint8_t(64)),5);
    messages.addEvent(MidiMessage::noteOff(1,52),30);
    source.processBlock(audio,messages);
    auto &slot=source.sequences.slots[0];
    require(slot.length.load()==1 && ((slot.data[0].load()>>41)&127)==32);
    require(std::abs(source.engine->arp.keyVelocity-32.f/127)<1.e-6);
    require(std::abs(source.engine->velocity-32.f/127)<1.e-6);
    source.sequences.recording.store(-1);
    menu.setSelectedId(4,sendNotificationSync);
    auto select=[&](String id,float value) {
      source.state.getParameter(id)->setValueNotifyingHost(value);
    };
    select("sequence",1.f/12);
    select("seqKeys",1);
    select("arpOn",1);
    select("sendPattern",1);
    source.processBlock(audio,messages);
    require(messages.getNumEvents()==1 && (*messages.begin()).getMessage().getVelocity()==32);
  }
  {
    Instrument seq;
    seq.prepareToPlay(48000,128);
    Editor ui(seq);
    auto &io=ui.jackPanel;
    require(io.receivePC.getToggleState() && !io.sendPC.getToggleState());
    io.sendPC.setToggleState(true,sendNotificationSync);
    require(seq.sendProgram->load()==1);
    for(int i=0;i<12;++i)
      seq.sequences.slots[i].append(49+i);
    auto set=[&](String id,float value) {
      seq.state.getParameter(id)->setValueNotifyingHost(value);
    };
    set("inputChannel", 4.f/16);
    set("arpOn",1);
    set("seqKeys",1);
    set("sendPattern",1);
    AudioBuffer<float> audio(2,128);
    MidiBuffer midi;
    auto select=[&](int ch,int index) {
      midi.clear();
      midi.addEvent(MidiMessage::programChange(ch,index),67);
      audio.clear();
      seq.processBlock(audio,midi);
    };
    select(3,0);
    require(midi.isEmpty() && seq.pattern->load()==0);
    for(int i=0;i<12;++i) {
      select(4,i);
      require(seq.pattern->load()==i+1 && seq.getCurrentProgram()==i);
      int starts=0;
      for(auto event:midi){
        auto msg=event.getMessage();
        require(!msg.isProgramChange());
        if(msg.isNoteOn()){
          ++starts;
          require(event.samplePosition==67 && msg.getNoteNumber()==48+i);
        }
      }
      require(starts==1);
    }
    for (int value : {12, 13, 127}) {
      select(4,value);
      require(seq.getCurrentProgram()==11);
    }
    io.receivePC.setToggleState(false,sendNotificationSync);
    select(4,1);
    require(seq.getCurrentProgram()==11);
    io.receivePC.setToggleState(true,sendNotificationSync);
    seq.sequences.recording.store(11);
    select(4,1);
    require(seq.getCurrentProgram()==11 && seq.sequences.recording.load()==11);
    seq.sequences.recording.store(-1);
    ui.arpPanel.pattern.setSelectedId(3,sendNotificationSync);
    midi.clear();
    seq.processBlock(audio,midi);
    int sent=0;
    for(auto event:midi)
      if(event.getMessage().isProgramChange()){
        require(event.getMessage().getProgramChangeNumber()==1);
        ++sent;
      }
    require(sent==1);
    std::cout<<"Native MIDI PC 1-12, offset 67, channel, out-of-range, recording lock and panel send PASS"<<std::endl;
  }
  {
    Instrument link;
    link.prepareToPlay(48000,128);
    Editor ui(link);
    auto &io=ui.jackPanel;
    require(io.sendPanel.getSelectedId()==1 && io.readPanel.getSelectedId()==1);
    for(int i=1;i<=3;i++){
      io.sendPanel.setSelectedId(i,sendNotificationSync);
      io.readPanel.setSelectedId(i,sendNotificationSync);
      require(link.panelCC.transmit->load()==i-1 && link.panelCC.receive->load()==i-1);
    }
    AudioBuffer<float> audio(2,128);
    MidiBuffer midi;
    auto control=[&](int ch,int cc,int value){
      audio.clear();
      midi.addEvent(MidiMessage::controllerEvent(ch,cc,value),0);
      link.processBlock(audio,midi);
      require(midi.isEmpty());
    };
    auto param=link.state.getParameter("timeMs");
    float v=param->getValue();
    control(2,12,90);
    control(1,44,13);
    require(param->getValue()==v);
    control(2,44,30);
    require(std::abs(param->getValue()-(90*128+30)/16383.f)<1.e-6);
    control(1,12,11);
    require(std::abs(param->getValue()-(11*128+13)/16383.f)<1.e-6);
    io.readPanel.setSelectedId(1,sendNotificationSync);
    control(2,12,0);
    control(2,44,0);
    require(std::abs(param->getValue()-(11*128+13)/16383.f)<1.e-6);
    std::cout<<"Panel UI, split 14-bit pairs by channel, reverse order, input disable PASS"<<std::endl;
  }
  Instrument processor;
  processor.prepareToPlay(48000, 512);
  Editor editor(processor);
  editor.cvButton.setToggleState(true, sendNotificationSync);
  auto &flow = editor.routing;
  require(flow.poly.isVisible() && !flow.priority.isVisible());
  editor.voices.setSelectedId(1, sendNotificationSync);
  flow.update(0, true);
  require(!flow.poly.isVisible() && flow.priority.isVisible());
  flow.priority.setSelectedId(2, sendNotificationSync);
  flow.curve.setSelectedId(3, sendNotificationSync);
  flow.gated.setToggleState(true, sendNotificationSync);
  require(processor.priority->load() == 1 && processor.curve->load() == 2 &&
          processor.gated->load() == 1);
  editor.voices.setSelectedId(3, sendNotificationSync);
  flow.update(0, true);
  require(!flow.poly.isVisible() && !flow.priority.isVisible());
  flow.update(0);
  require(flow.poly.isVisible());
  flow.priority.setSelectedId(1, sendNotificationSync);
  flow.curve.setSelectedId(1, sendNotificationSync);
  flow.gated.setToggleState(false, sendNotificationSync);
  auto &anchor = editor.fxPanel.anchor;
  require(anchor.getSelectedId() == 1);
  anchor.setSelectedId(6, sendNotificationSync);
  require(processor.anchor->load() == 5 && anchor.getText() == "160 Hz");
  anchor.setSelectedId(1, sendNotificationSync);
  auto &io = editor.jackPanel;
  require(io.send.getSelectedId() == 1 && !io.steps.getToggleState() &&
          !io.notes.getToggleState());
  for (int i = 16; i >= 1; --i) {
    io.send.setSelectedId(i, sendNotificationSync);
    require(processor.sendChannel->load() == i - 1);
    io.notes.setToggleState(i % 2 == 0, sendNotificationSync);
    io.steps.setToggleState(i > 1, sendNotificationSync);
    require(processor.sendKeys->load() == (i % 2 == 0) &&
            processor.sendPattern->load() == (i > 1));
  }
  require(io.pulses.getSelectedId() == 4 && !io.always.getToggleState() &&
          !io.locked.getToggleState());
  for (int i = 1; i <= 14; ++i) {
    io.pulses.setSelectedId(i, sendNotificationSync);
    require(processor.outputPPQN->load() == i - 1);
    require(io.pulses.getText() == String(PulseClock::resolutions[i]) + " PPQN");
  }
  io.pulses.setSelectedId(4, sendNotificationSync);
  for (bool state : {true, false}) {
    io.always.setToggleState(state, sendNotificationSync);
    io.locked.setToggleState(state, sendNotificationSync);
    require(processor.clockAlways->load() == state && processor.keyGrid->load() == state);
  }
  auto &routes = editor.cvPanel;
  for (bool more : {false, true}) {
    routes.page.setToggleState(more, sendNotificationSync);
    routes.mult.setToggleState(true, sendNotificationSync);
    require(routes.socket[0].isVisible() && !routes.page.isVisible());
    for (int i = 0; i < 8; i++) {
      auto &box = routes.socket[i];
      require(box.getNumItems() == 50);
      for (int n=46; n<=50; ++n) {
        box.setSelectedId(n,sendNotificationSync);
        require(processor.multTimings[i]->load()==n-45 && box.getSelectedId()==n);
      }
      for (int n : {44,45}) {
        box.setSelectedId(n,sendNotificationSync);
        require(processor.multTimings[i]->load()==0 && processor.multGates[i]->load()==n-43 && box.getSelectedId()==n);
      }
      for (int n = 36; n <= 43; ++n) {
        box.setSelectedId(n, sendNotificationSync);
        require(processor.multGates[i]->load()==0 && processor.multWaves[i]->load() == n - 35 && box.getSelectedId() == n);
      }
      for (int n = 35; n >= 1; --n) {
        box.setSelectedId(n, sendNotificationSync);
        require(processor.sockets[i]->load() == n - 1 && processor.multWaves[i]->load()==0);
      }
    }
    if (!more) {
      routes.setSize(940, 286);
      int id = 0;
      for (int option : {1, 35, 36, 8, 4, 5, 39, 42})
        routes.socket[id++].setSelectedId(option + 1, sendNotificationSync);
      editor.audioButton.setToggleState(true,sendNotificationSync);
      auto &audio=editor.audioPanel;
      for(int jack=0;jack<8;++jack) {
        bool used=jack==0 || jack==1 || jack==4 || jack==7;
        require(audio.multLink[jack].isVisible()==used);
        require((jack%2 ? audio.pwm[jack/2] : audio.choices[3*(jack/2)+1]).isVisible()!=used);
      }
      audio.multLink[0].onClick();
      require(routes.isVisible() && routes.mult.getToggleState());
      auto image = routes.createComponentSnapshot(routes.getLocalBounds());
      auto stream = File::getCurrentWorkingDirectory().getChildFile("build/Mults.png").createOutputStream();
      require(stream != nullptr);
      stream->setPosition(0);
      stream->truncate();
      require(PNGImageFormat().writeImageToStream(image, *stream));
      for (auto &box : routes.socket)
        box.setSelectedId(1, sendNotificationSync);
    }
    routes.mult.setToggleState(false, sendNotificationSync);
    require(routes.page.isVisible() && !routes.socket[0].isVisible() &&
            routes.signal[4].isVisible() == more && routes.menus[2].isVisible() != more);
  }
  routes.page.setToggleState(false, sendNotificationSync);
  std::cout << "Two mults, eight sockets, 50 choices and page return PASS" << std::endl;
  for (int row = 0; row < 6; ++row) {
    for (int gain = 0; gain < 2; ++gain) {
      auto &menu = row < 3 ? routes.menus[2 + row * 4 + gain]
                           : routes.signal[4 + (row - 3) * 4 + gain];
      int direct = row < 3 ? cvSources.size() : signalOptions(4).size();
      auto *tap = processor.returns[2 * row + gain];
      for (int option = 1; option < returnChoices.size(); ++option) {
        menu.setSelectedId(direct + option, sendNotificationSync);
        require(tap->load() == option && menu.getText() == returnChoices[option]);
      }
      const int idx = 2 * row + gain;
      auto options = linkOptions(idx);
      auto *link = processor.utilityLinks[idx];
      for (int opt = 1; opt < options.size(); ++opt) {
        menu.setSelectedId(direct + returnChoices.size() - 1 + opt, sendNotificationSync);
        require(link->load() == opt && menu.getText() == options[opt]);
      }
      menu.setSelectedId(direct + 2, sendNotificationSync);
      require(link->load() == 0 && tap->load() == 2);
      menu.setSelectedId(ControlVoltage::osc2 + 1, sendNotificationSync);
      require(tap->load() == 0 && menu.getText() == "Osc 2");
      menu.setSelectedId(1, sendNotificationSync);
    }
  }
  require(routes.cutoffLink.isVisible() && routes.cutoffLink.getToggleState());
  routes.cutoffLink.setToggleState(false, sendNotificationSync);
  require(processor.linkCutoff->load() == 0);
  routes.cutoffLink.setToggleState(true, sendNotificationSync);
  require(processor.linkCutoff->load() == 1);
  require(routes.channel.isVisible() && !routes.mirror.isVisible());
  for (int ch = 16; ch >= 0; --ch) {
    routes.channel.setSelectedId(ch + 1, sendNotificationSync);
    require(processor.inputChannel->load() == ch);
  }
  require(routes.quality.getToggleState());
  routes.quality.setToggleState(false, sendNotificationSync);
  require(processor.oversampling->load() == 0);
  routes.quality.setToggleState(true, sendNotificationSync);
  require(processor.oversampling->load() == 1);
  routes.page.setToggleState(true, sendNotificationSync);
  require(!routes.cutoffLink.isVisible() && !routes.channel.isVisible());
  require(routes.mirror.isVisible() && routes.mirror.getSelectedId() == 2);
  for (int mode = 0; mode <= Engine::followActive; ++mode) {
    routes.mirror.setSelectedId(mode + 1, sendNotificationSync);
    require(processor.mirror->load() == mode);
  }
  routes.mirror.setSelectedId(2, sendNotificationSync);
  std::cout << "CV mirroring, all channels and MIDI 1 to 16 PASS" << std::endl;
  require(routes.signal[0].isVisible() && !routes.menus[0].isVisible());
  require(routes.audio[3].isVisible() && !routes.audio[0].isVisible());
  require(routes.pulseMode.isVisible() && routes.pulseMode.getNumItems() == 15);
  require(routes.pulseMode.getText() == "One step");
  routes.signal[1].setSelectedId(2, sendNotificationSync);
  for (int i = 1; i <= 14; ++i) {
    routes.pulseMode.setSelectedId(i + 1, sendNotificationSync);
    require(processor.clockPPQN->load() == i);
    require(routes.pulseMode.getText() == String(PulseClock::resolutions[i]) + " PPQN");
  }
  routes.pulseMode.setSelectedId(14, sendNotificationSync);
  routes.audio[4].setSelectedId(UtilityAudio::filter1 + 1,
                                sendNotificationSync);
  routes.signal[8].setSelectedId(ControlVoltage::osc2 + 1,
                                 sendNotificationSync);
  routes.signal[9].setSelectedId(ControlVoltage::osc3 + 1,
                                 sendNotificationSync);
  require(processor.utilityAudio[4]->load() == UtilityAudio::filter1);
  routes.signal[0].setSelectedId(2, sendNotificationSync);
  routes.signal[4].setSelectedId(ControlVoltage::sampleHold + 1,
                                 sendNotificationSync);
  routes.signal[6].setSelectedId(ControlVoltage::cut1 + 1,
                                 sendNotificationSync);
  routes.amount[3].setValue(.47, sendNotificationSync);
  {
    auto image = editor.createComponentSnapshot(editor.getLocalBounds());
    auto stream = File::getCurrentWorkingDirectory()
                      .getChildFile("build/Routes.png")
                      .createOutputStream();
    require(stream != nullptr);
    stream->setPosition(0);
    stream->truncate();
    require(PNGImageFormat().writeImageToStream(image, *stream));
  }
  routes.audio[4].setSelectedId(1, sendNotificationSync);
  routes.page.setToggleState(false, sendNotificationSync);
  require(!routes.signal[0].isVisible() && routes.menus[0].isVisible());
  editor.arpButton.setToggleState(true, sendNotificationSync);
  auto &panel = editor.arpPanel;
  require(!routes.pulseMode.isVisible());
  processor.arpHz.store(0);
  editor.timerCallback();
  require(panel.following && !panel.tap.isEnabled() && !panel.host.isEnabled());
  processor.arpHz.store(8);
  editor.timerCallback();
  require(panel.hz == 8 && !panel.speed.isVisible());
  routes.signal[1].setSelectedId(1, sendNotificationSync);
  routes.pulseMode.setSelectedId(1, sendNotificationSync);
  editor.timerCallback();
  require(!panel.following && panel.tap.isEnabled());
  std::cout << "Clock menu, 14 PPQN choices, external rate and return to internal PASS"
            << std::endl;
  panel.tapAt(1000);
  panel.tapAt(1500);
  auto bpm = [&] {
    return panel.tapParam->convertFrom0to1(panel.tapParam->getValue());
  };
  require(std::abs(bpm() - 120) < .1);
  panel.host.onClick();
  require(bpm() < 30);
  struct SwingTrace {
    float velocity = 0;
    int sample = 0;
    std::vector<int> times, notes;
    void on(int key) {
      times.push_back(sample);
      notes.push_back(key);
    }
    void off(int) {}
  } swingTrace;
  Arpeggiator arp;
  arp.stepHz = 10;
  arp.swing = .66;
  arp.order = 1;
  arp.repeatEnds = false;
  arp.enable(swingTrace, true);
  for (int key : {60, 64, 67})
    arp.press(swingTrace, key, 1);
  for (; swingTrace.sample < 600; ++swingTrace.sample)
    arp.tick(swingTrace, 1000);
  require(swingTrace.times == std::vector<int>{0, 132, 200, 332, 400, 532});
  require(swingTrace.notes == std::vector<int>{60, 64, 67, 64, 60, 64});
  AudioBuffer<float> b(2, 512);
  MidiBuffer messages;
  auto render = [&] {
    b.clear();
    processor.processBlock(b, messages);
  };
  auto press = [&](int key) {
    messages.addEvent(MidiMessage::noteOn(1, key, .85f), 0);
  };
  auto play = [&](std::initializer_list<int> keys) {
    for (int key : keys) {
      press(key);
      messages.addEvent(MidiMessage::noteOff(1, key), 160);
    }
    render();
    panel.update(-1, 8);
  };
  for (int i = 0; i < 12; i++) {
    panel.pattern.setSelectedId(i + 2, sendNotificationSync);
    panel.update(-1, 8);
    panel.record.onClick();
    play({48 + i, 55 + i, 60 + i, 64 + i});
    panel.extendStep();
    require(processor.sequences.slots[i].data[1].load() & Sequence::legato);
    panel.rest.onClick();
    panel.ratchet.setSelectedId(3, sendNotificationSync);
    play({60 + i});
    panel.ratchet.setSelectedId(1, sendNotificationSync);
    panel.tie.onClick();
    require(panel.tie.getToggleState());
    play({55 + i});
    require(!panel.tie.getToggleState() && (processor.sequences.slots[i].data[4].load() & Sequence::legato));
    play({60 + i});
    panel.rest.onClick();
    play({67 + i});
    panel.record.onClick();
    require(((processor.sequences.slots[i].data[0].load() >> 41) & 127) == 108);
    require(processor.sequences.slots[i].length.load() == 8);
  }
  panel.on.setToggleState(true, sendNotificationSync);
  press(60);
  render();
  require(processor.engine->arp.sounding == 75);
  panel.update(75, 8);
  auto image = editor.createComponentSnapshot(editor.getLocalBounds());
  auto stream = File::getCurrentWorkingDirectory()
                    .getChildFile("build/Sequence.png")
                    .createOutputStream();
  require(stream != nullptr);
  stream->setPosition(0);
  stream->truncate();
  require(PNGImageFormat().writeImageToStream(image, *stream));
  messages.addEvent(MidiMessage::noteOff(1, 60), 0);
  render();
  panel.record.onClick();
  for (int i = 8; i < 256; i++)
    play({59, 66, 71, 75});
  require(processor.sequences.slots[11].length.load() == 256 &&
          processor.sequences.recording.load() == -1);
  MemoryBlock saved;
  processor.getStateInformation(saved);
  Instrument recall;
  recall.setStateInformation(saved.getData(), int(saved.getSize()));
  for (int i = 0; i < 12; i++) {
    auto &a = processor.sequences.slots[i], &c = recall.sequences.slots[i];
    require(a.length.load() == c.length.load());
    for (int j = 0; j < a.length.load(); j++)
      require(a.data[j].load() == c.data[j].load());
  }
  // Trace one gate per 100 samples independently of audio envelope tails.
  struct Trace {
    float velocity = 0;
    int frame = 0;
    std::vector<std::pair<int, int>> attacks;
    int firstRelease = -1;
    void on(int n) { attacks.emplace_back(frame, n); }
    void off(int) {
      if (firstRelease < 0)
        firstRelease = frame;
    }
  } trace;
  Arpeggiator a;
  a.bank = &recall.sequences;
  a.stepHz = 10;
  a.gate = .5;
  a.configure(trace, 0, true);
  a.press(trace, 60, .9f);
  for (; trace.frame < 400; trace.frame++) {
    if (trace.frame == 225)
      a.press(trace, 62, .9f);
    a.tick(trace, 1000);
  }
  require(trace.firstRelease == 150 && trace.attacks.size() == 7 &&
          trace.attacks[4] == std::pair{300, 62} &&
          trace.attacks[5].first == 334 && trace.attacks[6].first == 367);
}

void checkSoundStrip() {
  Instrument processor;
  processor.prepareToPlay(48000, 512);
  Editor editor(processor);
  auto &strip = editor.strip;
  auto require = [](bool ok) {
    if (!ok)
      throw std::runtime_error("sound selector regression");
  };
  require(strip.tone.getTextFromValue(100) == "100%" &&
          strip.tone.getTextFromValue(0) == "0%");
  MemoryBlock empty;
  processor.getStateInformation(empty);
  auto &seq = processor.sequences.slots[3];
  seq.append(62);
  for (int i = 1; i <= int(strip.bank.size()); i++) {
    strip.selector.setSelectedId(i, sendNotificationSync);
    require(strip.identify() == i - 1 && seq.length.load() == 1 &&
            seq.data[0].load() == 62);
  }
  strip.copy.onClick();
  auto baseline = strip.snapshot();
  strip.b.onClick();
  auto *cut = processor.state.getParameter("cutoff");
  cut->setValueNotifyingHost(.625f);
  strip.refresh();
  require(strip.identify() < 0 && strip.selector.getText().endsWith("*"));
  auto edited = strip.snapshot();
  strip.a.onClick();
  require(strip.snapshot() == baseline);
  strip.b.onClick();
  require(strip.snapshot() == edited);
  MemoryBlock state;
  strip.tone.setValue(37, sendNotificationSync);
  processor.getStateInformation(state);
  {
    Instrument fresh;
    fresh.setStateInformation(state.getData(), int(state.getSize()));
    Editor reopened(fresh);
    auto &ui = reopened.strip;
    auto matches = [&](const auto &expected) {
      auto got = ui.snapshot();
      for (size_t i = 0; i < got.size(); ++i)
        require(std::abs(got[i] - expected[i]) < 1.e-5f);
    };
    require(ui.sideB && std::abs(fresh.tone->load() - 37) < .001f);
    matches(edited);
    ui.a.onClick();
    matches(baseline);
    require(fresh.tone->load() == 0 &&
            fresh.sequences.slots[3].data[0].load() == 62 &&
            fresh.sequences.slots[3].length.load() == 1);
    ui.b.onClick();
    matches(edited);
    fresh.setStateInformation(empty.getData(), int(empty.getSize()));
    ui.refresh();
    require(!ui.sideB && !fresh.pair.valid && fresh.tone->load() == 0 &&
            ui.identify() == 0);
  }
  strip.prev.onClick();
  require(strip.identify() == int(strip.bank.size()) - 2);
  strip.next.onClick();
  strip.next.onClick();
  require(strip.identify() == 0);

  strip.a.onClick();
  strip.load(1);
  strip.b.onClick();
  strip.load(2);
  cut->setValueNotifyingHost(cut->convertTo0to1(2060));
  strip.a.onClick();
  AudioBuffer<float> buffer(2, 512);
  MidiBuffer midi;
  midi.addEvent(MidiMessage::noteOn(1, 30, .9f), 0);
  for (float percent : {0.f, 50.f, 100.f, 50.f, 0.f}) {
    strip.tone.setValue(percent, sendNotificationSync);
    buffer.clear();
    processor.processBlock(buffer, midi);
    float expected = 515.f * std::pow(4.f, percent * .01f);
    require(std::abs(processor.engine->cutoff - expected) < .1f &&
            std::abs(processor.rack->blend - percent * .01f) < .001f &&
            buffer.getMagnitude(0, 512) > .0001f);
  }
}

// Wrap the editor's saved component in the JUCE host state format. From
// here on the demo runs through the separately loaded VST3 binary.
void toneDemo(AudioPluginFormatManager &manager,
              const PluginDescription &description, bool deep, bool mixer) {
  Instrument source;
  Editor editor(source);
  auto &strip = editor.strip;
  strip.load(1);
  strip.b.onClick();
  strip.load(mixer ? 1 : 2);
  if (!mixer) {
    auto *cut = source.state.getParameter("cutoff");
    cut->setValueNotifyingHost(cut->convertTo0to1(2060));
  }
  if (deep || mixer) {
    auto change = [&](String id, float value) {
      auto *p = source.state.getParameter(id);
      if (!p)
        throw std::runtime_error("Deep Tone parameter missing");
      p->setValueNotifyingHost(p->convertTo0to1(value));
    };
    if (mixer) {
      editor.fxPanel.mixer.setToggleState(true, sendNotificationSync);
      change("mixerCurve",1);
      change("mixerTaper",1.12f);
      change("mixNegative",.29f);
      change("mixPositive",.61f);
      change("mixKnee",.58f);
    } else {
      editor.fxPanel.deep.setToggleState(true, sendNotificationSync);
      change("routing",1);
      change("link",1);
      change("resB",.42f);
      change("tracking",.35f);
      change("envDepth",1.4f);
      change("attack",12);
      change("ampDecay",300);
      change("ampSustain",.75f);
      change("release",332);
      change("filterAttack",8);
      change("filterDecay",288);
      change("filterRelease",800);
      change("filterSustain",.3f);
      change("osc2Level",.72f);
      change("osc3Level",.31f);
      change("noise",.005f);
    }
  }
  auto save = [&] {
    MemoryBlock bytes, state;
    source.getStateInformation(bytes);
    XmlElement xml("VST3PluginState");
    xml.createNewChildElement("IComponent")
        ->addTextElement(bytes.toBase64Encoding());
    AudioProcessor::copyXmlToBinary(xml, state);
    return state;
  };
  auto b = save();
  strip.a.onClick();
  auto a = save();
  if (mixer) {
    if (!source.morphMixer->load() || !source.pair.valid)
      throw std::runtime_error("Mixer morph lost on side change");
    source.prepareToPlay(48000,128);
    strip.tone.setValue(50,sendNotificationSync);
    AudioBuffer<float> buffer(2,128);
    buffer.clear();
    MidiBuffer notes;
    source.processBlock(buffer,notes);
    auto &e = *source.engine;
    if (e.asymmetric != .5f || std::abs(e.mixerTaper-1.12f)>.0001f ||
        std::abs(e.mixerCurve.negative-.29f)>.0001f)
      throw std::runtime_error("Mixed circuit midpoint");
    source.state.getParameter("mixerCurve")->setValueNotifyingHost(1.f);
    source.processBlock(buffer,notes);
    if (e.asymmetric != 1 || std::abs(e.mixerTaper-2.06f)>.0001f ||
        std::abs(e.mixerCurve.negative-.345f)>.0001f ||
        std::abs(e.mixerCurve.positive-.755f)>.0001f ||
        std::abs(e.mixerCurve.knee-.65f)>.0001f)
      throw std::runtime_error("Mixer profile midpoint");
    source.releaseResources();
    std::cout << "Mixer circuit blend and asymmetric profile midpoint PASS" << std::endl;
  }
  if (deep) {
    if (source.deepTone->load()!=1 || !source.pair.valid)
      throw std::runtime_error("Deep Tone lost on side change");
    source.prepareToPlay(48000,128);
    strip.tone.setValue(50,sendNotificationSync);
    AudioBuffer<float> buffer(2,128);
    buffer.clear();
    MidiBuffer notes;
    source.processBlock(buffer,notes);
    auto &e = *source.engine;
    if (e.route != 2 || e.otherRoute != 1 || e.routeAmount != .5f ||
        std::abs(e.amp.attack-.006f)>.00001f || std::abs(e.amp.release-.166f)>.00001f ||
        std::abs(e.amp.decay-.6f)>.00001f || std::abs(e.contour.attack-.004f)>.00001f ||
        std::abs(e.contour.decay-.144f)>.00001f || std::abs(e.res2-.235f)>.0001f ||
        std::abs(e.tracking-.175f)>.0001f || std::abs(e.gain[1]-.6f)>.0001f)
      throw std::runtime_error("Deep Tone midpoint");
    source.releaseResources();
    std::cout << "Deep Tone midpoint, timing, resonance, tracking and levels PASS" << std::endl;
  }
  constexpr int step = 5625, length = 32 * step;
  MidiBuffer score;
  atlantaPart(
      0, [](String, float) {},
      [&](double pos, int note, double duration) {
        if (pos < 32 || pos >= 64)
          return;
        int start = roundToInt((pos - 32) * step);
        score.addEvent(MidiMessage::noteOn(1, note, .9f), start);
        score.addEvent(MidiMessage::noteOff(1, note),
                       start + roundToInt(duration * step));
      });
  auto render = [&](const MemoryBlock &state, int size, float position,
                    bool recall) {
    String err;
    auto create = [&] {
      auto instance =
          manager.createPluginInstance(description, 48000, size, err);
      if (!instance)
        throw std::runtime_error(err.toStdString());
      instance->prepareToPlay(48000, size);
      return instance;
    };
    auto inst = create();
    inst->setStateInformation(state.getData(), int(state.getSize()));
    if (recall) {
      MemoryBlock host;
      inst->getStateInformation(host);
      inst = create();
      inst->setStateInformation(host.getData(), int(host.getSize()));
    }
    if ((deep || mixer) && position < 0 && position != -2) {
      auto dir = File::getCurrentWorkingDirectory().getChildFile("build/deep");
      if (!dir.createDirectory().wasOk() || !inst->getVST3Client())
        throw std::runtime_error("Deep Tone folder");
      auto preset = inst->getVST3Client()->getPreset();
      if (!dir.getChildFile(String(mixer ? "Cinder" : "Fathom") + (&state == &a ? " A.vstpreset" : " B.vstpreset"))
              .replaceWithData(preset.getData(),preset.getSize()))
        throw std::runtime_error("Deep Tone preset");
    }
    AudioProcessorParameter *tone = nullptr;
    for (auto *param : inst->getParameters())
      if (param->getName(64) == "Tone A to B")
        tone = param;
    if (!tone)
      throw std::runtime_error("No tone control");
    AudioBuffer<float> audio(2, size);
    std::vector<float> out;
    for (int start = 0; start < length; start += size) {
      MidiBuffer notes;
      notes.addEvents(score, start, size, -start);
      audio.clear();
      if (position >= 0)
        tone->setValueNotifyingHost(position);
      if (position == -2)
        tone->setValueNotifyingHost(std::min(1.f, float(start) / (16 * step)));
      inst->processBlock(audio, notes);
      for (int i = 0; i < std::min(size, length - start); ++i)
        for (int c = 0; c < 2; ++c)
          out.push_back(audio.getSample(c, i));
    }
    inst->releaseResources();
    return out;
  };
  auto dry = render(a, 128, -1, false), wet = render(b, 128, -1, false),
       sweep = render(a, 128, -2, true);
  auto compare = [](const auto &ref, auto test) {
    float peak = 0;
    for (size_t i = 0; i < ref.size(); ++i) {
      if (!std::isfinite(test[i]) || !std::isfinite(ref[i]))
        throw std::runtime_error("Nonfinite tone");
      peak = std::max(peak, std::abs(test[i] - ref[i]));
    }
    std::cout << "Endpoint peak error " << peak << std::endl;
    if (peak > 1.e-4f)
      throw std::runtime_error("Tone endpoint mismatch");
  };
  compare(dry, render(b, 512, 0, true));
  compare(wet, render(a, 127, 1, true));
  compare(sweep, render(a, 128, -2, false));
  if (deep || mixer) {
    compare(render(a,127,.5f,true),render(b,512,.5f,true));
    compare(render(a,512,.25f,false),render(b,127,.25f,true));
  }
  if (dry == wet || dry == sweep || wet == sweep)
    throw std::runtime_error("Inactive morph");
  auto folder = File::getCurrentWorkingDirectory().getChildFile("build");
  for (auto *data : {&dry, &sweep})
    if (!folder.getChildFile(String(mixer ? "Cinder" : deep ? "Fathom" : "Tone") + (data == &dry ? "-A.f32" : "-Sweep.f32"))
             .replaceWithData(data->data(), data->size() * sizeof(float)))
      throw std::runtime_error("Tone export");
  std::cout << "VST3 808 endpoints, repeat sweep and project restore PASS"
            << std::endl;
}

// Produce portable examples through the same processor state path as project
// recall. The host renders and reloads the resulting VST3 presets separately.
void sequenceSeeds(AudioPluginFormatManager &manager,
                   const PluginDescription &description) {
  auto dir =
      File::getCurrentWorkingDirectory().getChildFile("build/independent");
  if (!dir.createDirectory().wasOk())
    throw std::runtime_error("sequence folder");
  for (int type : {0, 1, 2, 3, 4, 5, 6, 7}) {
    Instrument source;
    Editor editor(source);
    auto &panel = editor.arpPanel;
    auto set = [&](String id, float v) {
      auto *p = source.state.getParameter(id);
      if (!p)
        throw std::runtime_error(id.toStdString());
      p->setValueNotifyingHost(p->convertTo0to1(v));
    };
    auto &seq = source.sequences.slots[0];
    auto add = [&](int key, int velocity = 100, int repeats = 1) {
      seq.append(key == -2   ? Sequence::tie
                 : key == -1 ? 0
                             : uint64_t(key + 1) | (uint64_t(velocity) << 41) |
                                   (uint64_t(repeats) << 32));
    };
    if (type == 0) {
      add(48);
      add(55);
      add(-1);
      add(60);
      for (int key : {72, 69, 67, 65})
        source.sequences.slots[1].append(key + 1);
      for (int key : {48, 48, 60, 60})
        source.sequences.slots[2].append(key + 1);
      set("wave", 3);
      set("voices", 2);
      set("allocation", 1);
      set("spread", 0);
      set("ampSustain", 1);
      set("release", 10);
      set("attack", 2);
      set("arpClock", 0);
      set("arpRate", 4);
      set("arpGate", 80);
      for (int i = 1; i <= 4; ++i)
        set("osc" + String(i) + "Level", .45f);
    } else if (type >= 6) {
      editor.strip.load(14);
      set("tapBpm", 128);
      set("arpGate", 64);
      set("voices", 2);
      set("attack", 6);
      set("release", 20);
      set("ampSustain", .82f);
      set("cutoff", 570);
      set("envDepth", 3);
      set("filterAttack", 4);
      set("filterDecay", 87);
      set("filterSustain", .18f);
      set("filterRelease", 38);
      for (int velocity : {115,64,0,110,70,0,88,64,112,0,61,104,0,120,73,0})
        add(velocity ? 60 : -1, velocity, velocity == 104 ? 2 : 1);
      set("signal4", ControlVoltage::stepGate);
      set("signal7", 1);
      set("signal8", ControlVoltage::stepGate);
      set("signal9", ControlVoltage::stepVelocity);
      set("signal11", -.45f);
      if (type == 7) {
        set("triggerRoute0", 2);
        set("triggerRoute1", 1);
      }
    } else if (type >= 4) {
      editor.strip.load(3);
      set("voices", 0);
      set("legatoGlide", 1);
      set("glide", 105);
      set("arpGate", 83);
      set("tapBpm", 128);
      for (int key : {30,-2,-2,42,30,-2,-2,-1,-1,-1,30,-2,-1,42,30,-2,
                      30,-2,-2,-2,-1,-1,33,42,33,-1,31,-2,30,-2,-2,-1}) {
        int i = seq.length.load();
        add(key);
        if (type == 5 && (i == 3 || i == 4 || i == 14 || i == 23 || i == 24))
          seq.data[i].fetch_or(Sequence::legato);
      }
    } else if (type == 1 || type == 3) {
      editor.strip.load(3);
      set("voices", 1);
      set("allocation", 3);
      set("glide", 0);
      set("osc3Level", .4f);
      set("osc4Level", .18f);
      set("osc3Range", 2);
      set("osc4Range", 2);
      set("arpGate", 86);
      set("tapBpm", 128);
      if (type == 3) {
        for (int note : {30,-2,-2,-2,-2,-2,-2,-2,-1,-1,30,-2,-1,42,30,-2})
          add(note);
        for (int note : {33,-2,30,-2,-1,-1,33,-2,-1,-1,31,-2,30,-2,-2,-1})
          source.sequences.slots[1].append(note == -2 ? Sequence::tie :
              note == -1 ? 0 : uint64_t(note+1) | (uint64_t(100)<<41));
        set("queueChanges", 1);
      } else {
        for (int k :
             {30, -2, -2, -2, -2, -2, -2, -2, -1, -1, 30, -2, -1, 42, 30, -2,
              30, -2, -2, -2, -1, -1, 33, -2, -1, -1, 31, -2, 30, -2, -2, -1})
          add(k);
      }
    } else {
      editor.strip.load(14);
      set("tapBpm", 128);
      set("attack", 35);
      set("release", 210);
      set("arpGate", 64);
      for (int k :
           {48, 55, 60, 69, 48, 72, 57, 64, 48, 55, 60, 66, 57, 60, 72, 69})
        add(k, 100, k == 66 ? 2 : 1);
      set("signal4", 24); // Step gate
      set("signal6", 1);
      set("signal7", .46f);
      set("signal8", 23); // Step pitch
      set("signal10", 2);
      set("signal11", .8f);
    }
    panel.pattern.setSelectedId(2, sendNotificationSync);
    panel.update(-1, 8);
    if (type == 0) {
      panel.menus[0].setSelectedId(3, sendNotificationSync);
      panel.update(-1, 8);
      if (!panel.avoid.isVisible() || panel.repeat.isVisible() ||
          !panel.resume.isEnabled() || !panel.queue.isVisible())
        throw std::runtime_error("sequence mode visibility");
      for (auto *control : {&panel.queue, &panel.resume, &panel.avoid})
        control->setToggleState(true, sendNotificationSync);
      if (!source.queueChanges->load() || !source.resumeKeys->load() ||
          !source.avoidRepeats->load())
        throw std::runtime_error("sequence mode binding");
      for (auto *control : {&panel.queue, &panel.resume, &panel.avoid})
        control->setToggleState(false, sendNotificationSync);
      panel.menus[0].setSelectedId(1, sendNotificationSync);
    }
    panel.keyMode.setSelectedId(3, sendNotificationSync);
    panel.update(-1, 8);
    if (panel.resume.isEnabled())
      throw std::runtime_error("resume requires keyed playback");
    panel.on.setToggleState(true, sendNotificationSync);
    panel.cvOnly.setToggleState(type == 2 || type >= 6, sendNotificationSync);
    if (!panel.keyMode.isVisible() || source.seqKeys->load() != 2 ||
        (source.arpCVOnly->load() > .5f) != (type == 2 || type >= 6))
      throw std::runtime_error("sequence UI");
    MemoryBlock bytes, state;
    source.getStateInformation(bytes);
    XmlElement xml("VST3PluginState");
    xml.createNewChildElement("IComponent")
        ->addTextElement(bytes.toBase64Encoding());
    AudioProcessor::copyXmlToBinary(xml, state);
    String error;
    auto p = manager.createPluginInstance(description, 48000, 512, error);
    if (!p || !p->getVST3Client())
      throw std::runtime_error("sequence VST3");
    p->prepareToPlay(48000, 512);
    p->setStateInformation(state.getData(), int(state.getSize()));
    auto preset = p->getVST3Client()->getPreset();
    auto name = type == 0 ? "Trace" : type == 1 ? "Underpass" : type == 2 ? "Afterglow" :
                type == 3 ? "Switch" : type == 4 ? "Slip-Pulse" : type == 5 ? "Slip-Glide" :
                type == 6 ? "Flare-Held" : "Flare-Gates";
    if (preset.getSize() < 48 ||
        !dir.getChildFile(String(name) + ".vstpreset")
             .replaceWithData(preset.getData(), preset.getSize()))
      throw std::runtime_error("sequence export");
    std::cout << name << " | " << seq.length.load() << " steps saved"
              << std::endl;
  }
}

// Load through the same file parser as Mix, then round-trip through a VST3
// instance. The preset carries the scale even on hosts that drop SysEx.
void tuningSeed(AudioPluginFormatManager &manager,
                const PluginDescription &desc) {
  auto dir = File::getCurrentWorkingDirectory().getChildFile("build/tuning");
  if (!dir.createDirectory().wasOk())
    throw std::runtime_error("tuning folder");
  std::vector<uint8_t> bytes{240, 126, 127, 8, 6, 0, 1};
  for (char c : std::string("F# neutral third"))
    bytes.push_back(uint8_t(c));
  for (int k = 0; k < 12; ++k) {
    bytes.push_back(k == 9 ? 96 : 64);
    bytes.push_back(0);
  }
  uint8_t sum = 0;
  for (size_t i = 1; i < bytes.size(); ++i)
    sum ^= bytes[i];
  bytes.insert(bytes.end(), {sum, 247});
  auto file = dir.getChildFile("Neutral.syx");
  if (!file.replaceWithData(bytes.data(), bytes.size()))
    throw std::runtime_error("syx export");
  Instrument source;
  Editor ui(source);
  ui.strip.load(6);
  auto &mix = ui.mixer;
  if (mix.importScale.isEnabled() || mix.importFile(file, 0))
    throw std::runtime_error("protected scale");
  for (int slot = 32; slot > 0; --slot) {
    mix.scale.setSelectedId(slot + 1, sendNotificationSync);
    if (source.selectedTable() != slot || !mix.importScale.isEnabled())
      throw std::runtime_error("scale binding");
  }
  if (!mix.importFile(file, 1))
    throw std::runtime_error("syx import");
  MemoryBlock bytesOut, state;
  source.getStateInformation(bytesOut);
  XmlElement xml("VST3PluginState");
  xml.createNewChildElement("IComponent")
      ->addTextElement(bytesOut.toBase64Encoding());
  AudioProcessor::copyXmlToBinary(xml, state);
  String error;
  auto p = manager.createPluginInstance(desc, 48000, 512, error);
  if (!p || !p->getVST3Client())
    throw std::runtime_error("scale host");
  p->prepareToPlay(48000, 512);
  p->setStateInformation(state.getData(), int(state.getSize()));
  auto preset = p->getVST3Client()->getPreset();
  if (preset.getSize() < 48 ||
      !dir.getChildFile("Neutral.vstpreset")
           .replaceWithData(preset.getData(), preset.getSize()))
    throw std::runtime_error("scale preset export");
  mix.clearScale.onClick();
  if (source.tunings.table[1].value[69].load() != 0)
    throw std::runtime_error("scale reset");
  source.setStateInformation(bytesOut.getData(), int(bytesOut.getSize()));
  for (int k = 0; k < 128; ++k)
    if (source.tunings.table[1].value[k].load() != (k % 12 == 9 ? .5f : 0.f))
      throw std::runtime_error("file tuning recall");
  std::cout << "32 user slots, protected 0, octave file import, reset and "
               "128-note project recall PASS"
            << std::endl;
}
