#pragma once
// Fixed physical coordinates in the 1400 x 690 reference layout.
// All controls share the processor's existing parameters and patch history.
struct InstrumentPanel final : Component, public TooltipClient {
  String getTooltip() override { return bay.routeHelp(hit(getMouseXYRelative().toFloat())); }
  Instrument &s;
  PatchPanel &bay;
  ArpPanel &arp;
  FlowPanel &flow;
  SoundPanel &sound;
  static constexpr int left[]{10,117,227,307,569,667,841,923,1135,1293,1394};
  static constexpr int top=100, bottom=532;
  const StringArray titles{"ARP / SEQ","MODULATION","UTIL 1","OSCILLATORS",
      "MIXER","FILTERS","UTIL 2","ENVELOPE GENERATORS","STEREO DELAY","OUTPUT"};
  struct Caption { int section; String text; Rectangle<int> box; };
  std::vector<Caption> labels;
  struct LampKey final : TextButton {
    Colour lamp;
    bool glow=false,showPress=true;
    LampKey(String name,Colour c) : TextButton(name),lamp(c) {}
    void light(bool on) { if (on!=glow) { glow=on; repaint(); } }
    void paintButton(Graphics &g,bool hover,bool down) override {
      auto r=getLocalBounds().toFloat().reduced(2);
      bool lit=glow || getToggleState() || (showPress && down);
      g.setColour(Colours::black);
      g.fillRoundedRectangle(r.expanded(1.5f),4);
      // A dark skirt stays behind the translucent, spring-loaded key.
      g.setColour(lamp.darker(3.2f));
      g.fillRoundedRectangle(r,3);
      auto face=r.withTrimmedBottom(down ? 1.f : 3.f).withTrimmedTop(down ? 2.f : 0.f);
      auto c=lit ? lamp : lamp.darker(2.3f);
      g.setGradientFill(ColourGradient(lit ? lamp.brighter(1.f) : c.brighter(.2f),
                                      face.getCentreX(),face.getCentreY(),c,face.getRight(),face.getBottom(),true));
      g.fillRoundedRectangle(face,3);
      g.setGradientFill(ColourGradient(Colours::white.withAlpha(.45f),0,face.getY(),
                                       Colours::white.withAlpha(0.f),0,face.getY()+5,false));
      g.fillRoundedRectangle(face.reduced(1.f),2);
      g.setColour(hasKeyboardFocus(true)||hover ? ink : lamp.withAlpha(.58f));
      g.drawRoundedRectangle(face,3,1.2f);
      g.setColour(lit ? printInk : ink);
      g.setFont(panelType(13,.035f));
      g.drawFittedText(getButtonText(),face.toNearestInt().reduced(1,0),Justification::centred,1);
    }
  };
  // Each bank owns one discrete host parameter. All three positions stay
  // visible and individually focusable, even on a compact panel.
  struct Selector final : Component {
    struct Position final : TextButton {
      bool keyPressed(const KeyPress &key) override {
        if (isEnabled() && key == KeyPress::spaceKey) {
          triggerClick();
          return true;
        }
        return TextButton::keyPressed(key);
      }
      void paintButton(Graphics &g, bool hover, bool down) override {
        auto face=getLocalBounds().toFloat().reduced(.75f,1.5f);
        bool on=getToggleState();
        g.setColour(Colours::black);
        g.fillRoundedRectangle(face.expanded(.6f),2);
        face=face.withTrimmedBottom(on || down ? 1 : 3).translated(0,on || down ? 1.f : 0.f);
        ColourGradient cap(on ? Colour(0xffffdf8d) : Colour(0xff46484a),0,2,
                           on ? Colour(0xffdc9f49) : Colour(0xff202123),0,face.getBottom(),false);
        cap.addColour(.18,on ? Colour(0xffffefb2) : Colour(0xff393a3c));
        g.setGradientFill(cap);
        g.fillRoundedRectangle(face,2);
        g.setColour(on ? printInk : enamelInk);
        g.setFont(panelType(12.5f,.01f));
        g.drawFittedText(getButtonText(),face.toNearestInt().reduced(1,0),Justification::centred,1);
        if(on) g.fillRect(getWidth()/2-3,getHeight()-6,6,2);
        if(hasKeyboardFocus(true)||hover) {
          g.setColour(Colours::white);
          g.drawRoundedRectangle(face,2,1.5f);
        }
      }
    };
    std::array<Position,3> keys;
    ParameterAttachment binding;
    Selector(RangedAudioParameter &param, const StringArray &labels)
        : binding(param,[this](float v){
            keys[roundToInt(v)].setToggleState(true,dontSendNotification);
          }) {
      jassert(param.getNumSteps()==3 && labels.size()==3);
      for(int i=0;i<3;++i) {
        auto &k=keys[i];
        addAndMakeVisible(k);
        k.setButtonText(labels[i]);
        k.setRadioGroupId(1); // Each bank has its own parent.
        k.setClickingTogglesState(true);
        const auto full=param.getName(64)+" - "+param.getText(param.convertTo0to1(float(i)),64);
        k.setTitle(full);
        k.setTooltip(full);
        k.setWantsKeyboardFocus(true);
        k.onClick=[this,i]{
          // Radio groups also notify the previously selected button.
          if(keys[i].getToggleState()) binding.setValueAsCompleteGesture(float(i));
        };
      }
      binding.sendInitialUpdate();
    }
    void resized() override {
      for(int i=0;i<3;++i)
        keys[i].setBounds(i*getWidth()/3,0,(i+1)*getWidth()/3-i*getWidth()/3,getHeight());
    }
  };
  OwnedArray<Selector> selectors;
  void bank(String id,int module,String title,int x,int y,StringArray labels) {
    auto* b=selectors.add(new Selector(*s.state.getParameter(id),labels));
    b->setName(id);
    caption(module,title,x,y,94);
    b->setBounds(x-45,y+15,90,29);
    addAndMakeVisible(b);
  }
  struct Port final : Button {
    InstrumentPanel &front;
    int id;
    String getTooltip() override { return front.bay.jackHelp(id < 6 ? id : id-6, id < 6, front.pending); }
    Port(InstrumentPanel &f,int i) : Button(i<6 ? f.bay.src[i] : f.bay.dst[i-6]),front(f),id(i) {
      setTitle((i<6 ? "Modulation source " : "Modulation destination ")+getName());
      onClick=[this] { front.patch(id); };
    }
    void mouseDrag(const MouseEvent &e) override {
      Button::mouseDrag(e);
      if (e.getDistanceFromDragStart()>4 && front.bay.editing<0)
        front.drag(id,e.getEventRelativeTo(&front).position);
    }
    void mouseUp(const MouseEvent &e) override {
      if (front.origin<0) { Button::mouseUp(e); return; }
      auto click=std::move(onClick);
      onClick=nullptr;
      Button::mouseUp(e);
      onClick=std::move(click);
      front.release(e.getEventRelativeTo(&front).position);
    }
    void paintButton(Graphics &g,bool hover,bool) override {
      auto &b=front.bay;
      float x=getWidth()*.5f;
      g.setOpacity(1.f);
      g.setImageResamplingQuality(Graphics::highResamplingQuality);
      g.drawImage(b.socket,Rectangle<float>(x-11,1,22,22));
      if (hover || hasKeyboardFocus(true) || (id<6 && front.pending==id)) {
        g.setColour(hasKeyboardFocus(true) ? gold : Colour(0xffff8753));
        g.drawEllipse(x-11,1,22,22,2);
      }
    }
  };
  struct CaptionDial { PanelDial *dial; int section; String id; };
  OwnedArray<PanelDial> dials;
  OwnedArray<ComboBox> menus;
  OwnedArray<LampKey> buttons;
  OwnedArray<Port> ports;
  std::vector<CaptionDial> controls;
  std::vector<std::unique_ptr<SourceMenu>> inputs;
  Slider pitch, wheel, depth;
  TextButton disconnect{"Unplug"};
  std::vector<std::unique_ptr<State::SliderAttachment>> da;
  std::vector<std::unique_ptr<State::ComboBoxAttachment>> ca;
  std::vector<std::unique_ptr<State::ButtonAttachment>> ba;
  LampKey *tap=nullptr,*delayTap=nullptr,*ping=nullptr,*multi=nullptr;
  int pending=-1, lastSlot=-1;
  const Image lenses[4]{
    ImageCache::getFromMemory(InstrumentArt::Lens0_png,InstrumentArt::Lens0_pngSize),
    ImageCache::getFromMemory(InstrumentArt::Lens1_png,InstrumentArt::Lens1_pngSize),
    ImageCache::getFromMemory(InstrumentArt::Lens2_png,InstrumentArt::Lens2_pngSize),
    ImageCache::getFromMemory(InstrumentArt::Lens3_png,InstrumentArt::Lens3_pngSize)};
  unsigned lastLights=0;
  std::array<float,72> last{};
  double tapStart=0, delayStart=0;
  bool armingTap=false;
  int savedDivision=5;
  ComboBox *freeMenu=nullptr, *clockMenu=nullptr;
  String delayReadout;
  PanelDial *freeTime=nullptr,*freeSpacing=nullptr,*syncTime=nullptr,*syncSpacing=nullptr;
  static constexpr double holdMs=800;
  static String rhythm(int index) {
    static const char* names[]{"Free","1/16","1/8 T","1/8","1/8 D","1/4","1/4 D"};
    return names[std::clamp(index,0,6)];
  }
  bool isPing() const {
    return raw("cross")==2 || (!raw("cross") && raw("ember")>.5f);
  }
  bool tapped() const {
    return raw("division") && raw("delayTapActive") && !raw(clockRowId(4));
  }
  void delayPress(double now,double held) {
    int div=int(raw("division"));
    if(div) savedDivision=div;
    if(held>=holdMs) {
      flow.lastHit=-1;
      flow.intervals=0;
      if(tapped()) {
        set("division",0);
        set("delayTapActive",0);
        armingTap=false;
      } else armingTap=!armingTap;
    } else if(armingTap || tapped()) {
      flow.tapAt(now);
      if(tapped()) armingTap=false;
    } else if(div) {
      set("division",0);
    } else {
      if(raw("delayTapActive")) set("delayTapActive",0);
      if(!raw(clockRowId(4)) && !raw("echoClock") && !s.hasHostTempo.load())
        set("echoClock",1);
      set("division",float(savedDivision));
    }
    refresh();
  }
  // Both knobs edit existing host choices. Spacing reads as a signed distance
  // from Time. Zero in the stored left menu retains legacy millisecond offsets.
  void turnClock(bool spacing,int v) {
    int right=int(raw("division")), left=int(raw("echoLeft"));
    if(!right) return;
    if(!spacing) set("division",float(v));
    if(spacing || left) {
      int next=std::clamp(spacing ? right+v : v+left-right,1,6);
      if(next!=left) set("echoLeft",float(next));
    }
    refresh();
  }
  void refreshDelay(double now) {
    int div=int(raw("division")), left=int(raw("echoLeft"));
    if(div) savedDivision=div;
    freeMenu->setVisible(!div);
    clockMenu->setVisible(div!=0);
    freeTime->setVisible(!div);
    freeSpacing->setVisible(!div);
    syncTime->setVisible(div!=0);
    syncSpacing->setVisible(div!=0);
    if(div) {
      syncTime->setValue(div,dontSendNotification);
      int offset=roundToInt(raw("offsetMs"));
      syncSpacing->setValue(left ? left-div : (offset>0)-(offset<0),dontSendNotification);
      auto label=left ? rhythm(left) : String(offset>0 ? "+" : "")+String(offset)+" ms";
      if(spacingLabel!=label) {
        spacingLabel=label;
        syncSpacing->updateText();
      }
    }
    const int rightMs=s.clockMs.load();
    String readout=div ? (rightMs ? "L "+String(s.leftMs.load())+"   R "+String(rightMs)+" ms"
                                  : String("Waiting for clock")) : String();
    if(readout!=delayReadout) {
      delayReadout=readout;
      repaint(1138,501,148,22);
    }
    const bool active=tapped();
    if(active) armingTap=false;
    bool held=delayTap->isDown() && delayStart>0 && now-delayStart>=holdMs;
    bool entering=armingTap || active;
    flow.refreshTap(now);
    String text="SYNC/TAP";
    if(held) text=entering ? "EXIT TAP" : "TAP";
    else if(entering) {
      if(flow.lastHit>=0 && flow.intervals<2) text="TAP "+String(flow.intervals+1)+"/3";
      else text=active ? "TAP "+String(roundToInt(raw("delayBpm"))) : String("TAP 0/3");
    }
    if(text!=delayTap->getButtonText()) delayTap->setButtonText(text);
    delayTap->light(held ? !entering : armingTap || (active ? (s.panelLights.load()&64u)!=0 : div!=0));
    ping->light(isPing());
  }
  String spacingLabel;
  bool coloured=false;
  bool light(int m) const { return coloured && (m==0 || m==3 || m==5 || m==8); }
  void finish(bool value) {
    coloured=value;
    for (auto &k:controls) k.dial->onLightPlate(light(k.section));
    repaint();
  }
  void caption(int section,String name,int x,int y,int w) {
    labels.push_back({section,name,{x-w/2,y,w,16}});
  }
  PanelDial* dial(int m,String id,String title,int x,int y,int width=66,int h=70) {
    auto* k=dials.add(new PanelDial);
    addAndMakeVisible(k);
    auto *parameter=s.state.getParameter(id);
    jassert(parameter!=nullptr);
    k->setName(id);
    k->setTitle(parameter->getName(64));
    k->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    k->setTextBoxStyle(Slider::TextBoxBelow,true,width,15);
    k->setColour(Slider::rotarySliderFillColourId,ink);
    k->setBounds(x-width/2,y+15,width,h);
    if(title.isNotEmpty()) caption(m,title,x,y,width);
    if(id=="division" || id=="echoLeft") {
      bool spacing=id=="echoLeft";
      k->setRange(spacing ? -5 : 1,spacing ? 5 : 6,1);
      k->setDoubleClickReturnValue(true,spacing ? 0 : 5);
      k->onValueChange=[this,k,spacing] { turnClock(spacing,roundToInt(k->getValue())); };
      k->textFromValueFunction=[this,spacing](double v) {
        return spacing ? spacingLabel : rhythm(roundToInt(v));
      };
      k->setVisible(false);
      controls.push_back({k,m,id});
      return k;
    }
    da.push_back(std::make_unique<State::SliderAttachment>(s.state,id,*k));
    k->textFromValueFunction=[this,id](double v) {
      if (id=="cutoff") return String(roundToInt(cutoffHz(v,s.wide->load()>.5f)))+" Hz";
      if (id.startsWith("osc") && id.endsWith("Tune"))
        return String(roundToInt(MixerModel::tune(float(v),sound.span(id.substring(3,4).getIntValue()-1),false,false)))+" ct";
      if (id=="resB" && !raw("link")) return String("Linked");
      if (id=="timeMs" && s.clockMs.load()>0) return String(s.clockMs.load())+" ms";
      if (id=="arpRate" && (raw("arpClock")>0 || arp.following)) {
        const auto hz=s.arpHz.load();
        return hz>0 ? String(hz,1)+" Hz" : String("Waiting");
      }
      if (id=="mainHz" || id=="auxRate" || id=="arpRate") return String(v,v>=100?0:2)+" Hz";
      if (id=="timeMs" || id=="offsetMs" || id=="glide") return String(roundToInt(v))+" ms";
      if (id=="spread") return String(v,1)+" ct";
      if (id=="pitchAmt" || id=="fine") return String(roundToInt(v))+" ct";
      if (id=="spacing" || id=="space" || id=="envDepth" || id=="cutAmt") return String(v,2);
      if (id=="drive") return String(v,2)+"x";
      if (id=="arpGate" || id=="swing") return String(roundToInt(v))+"%";
      for (auto &d:details)
        if (id==d.id && d.hi>100)
          return String(roundToInt(envelopeMs(v,d.hi,s.extended->load()>.5f)))+" ms";
      return String(roundToInt(v*100))+"%";
    };
    k->updateText();
    controls.push_back({k,m,id});
    return k;
  }
  void selectorDial(String id, int x, int y) {
    auto *k=dials.add(new PanelDial);
    auto *param=s.state.getParameter(id);
    k->setName(id);
    k->setTitle(param->getName(64));
    k->setTooltip(param->getName(64)+" - Drag or use arrow keys. Double-click to reset.");
    k->detents=param->getNumSteps();
    k->setMouseClickGrabsKeyboardFocus(true);
    k->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    k->setTextBoxStyle(Slider::TextBoxBelow,true,60,15);
    k->setColour(Slider::rotarySliderFillColourId,ink);
    k->setBounds(x-30,y,60,53);
    addAndMakeVisible(k);
    da.push_back(std::make_unique<State::SliderAttachment>(s.state,id,*k));
    k->setMouseDragSensitivity(20*(k->detents-1));
    // SliderAttachment supplies the same choice names and reset as the host.
    controls.push_back({k,3,id});
  }
  void menu(String id,int x,int y,int w,StringArray labels={},int source=-1) {
    auto *c=menus.add(new ComboBox);
    auto *p=s.state.getParameter(id);
    if (labels.isEmpty()) labels=p->getAllValueStrings();
    jassert(labels.size()==p->getNumSteps());
    c->setTitle(p->getName(64));
    c->setName(id);
    c->addItemList(labels,1);
    c->setBounds(x-w/2,y,w,29);
    addAndMakeVisible(c);
    if (source>=0) {
      inputs.push_back(std::make_unique<SourceMenu>(*c,s.state,id,returnId(source),
          StringArray{"Direct","Mix","VCF 1","VCF 2","Dly L","Dly R","Eur L","Eur R"},"Returns"));
      inputs.back()->addLinks(s.state,source,true);
    } else ca.push_back(std::make_unique<State::ComboBoxAttachment>(s.state,id,*c));
  }
  LampKey* key(String id,String name,int x,int y,int w,Colour tint=Colour(0xffff5747)) {
    auto *k=buttons.add(new LampKey(name,tint));
    addAndMakeVisible(k);
    k->setBounds(x-w/2,y,w,31);
    if (id.isNotEmpty()) {
      k->setClickingTogglesState(true);
      k->setTitle(s.state.getParameter(id)->getName(64));
      ba.push_back(std::make_unique<State::ButtonAttachment>(s.state,id,*k));
    }
    return k;
  }
  float raw(String id) const { return s.state.getRawParameterValue(id)->load(); }
  void set(String id,float v) {
    auto* p=s.state.getParameter(id);
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(v));
    p->endChangeGesture();
  }
  void patch(int i) {
    bay.refresh(true);
    if (i<6) {
      pending=pending==i ? -1 : i;
      if (pending>=0) { bay.source=i; bay.select(); }
    } else {
      if (pending>=0) {
        bay.source=pending;
        bay.connect(i-6);
      } else {
        int id=bay.cableAt(i-6);
        if (id<0) return;
        bay.target=i-6;
        bay.source=id/12;
        bay.select();
      }
      pending=-1;
    }
    refresh();
    repaint();
  }
  InstrumentPanel(Instrument &inst,PatchPanel &b,ArpPanel &a,FlowPanel &f,SoundPanel &c)
      :s(inst),bay(b),arp(a),flow(f),sound(c) {
    const int xs[]{151,878,973,1078,36,87,341,405,469,533,199,616,690,731,772,813,1174,1249};
    StringArray captions{"LFO","AUX","FILTER","AMP","MOD","BEND","PITCH 1","PITCH 2",
                         "PITCH 3","PITCH 4","PWM","DRIVE","CUT","SPACE","R1","R2","MIX","FDBK"};
    const int module[]{1,6,7,7,0,0,3,3,3,3,1,4,5,5,5,5,8,8};
    for (int i=0;i<18;i++) {
      auto* port=ports.add(new Port(*this,i));
      addAndMakeVisible(port);
      port->setBounds(xs[i]-14,133,28,31);
      caption(module[i],captions[i],xs[i],118,module[i]==5 ? 41 : 59);
    }
    dial(0,"arpRate","RATE",61,185,80,77);
    menu("arpClock",61,285,91,{"Free","1/32","16 T","1/16","8 T","1/8","1/4"});
    bank("arpOrder",0,"DIRECTION",61,313,{"Ord","F/B","Rnd"});
    bank("arpOct",0,"OCTAVES",61,357,{"1","2","3"});
    StringArray slots{"Arp"};
    for(int n=1;n<=12;n++) slots.add("Seq "+String(n));
    menu("sequence",61,403,91,slots);
    dial(0,"arpGate","GATE",61,434,80,48);
    dial(1,"mainHz","RATE",170,185,80,77);
    dial(1,"pitchAmt","PITCH",144,287,52,60);
    dial(1,"cutAmt","CUTOFF",196,287,52,60);
    dial(1,"widthAmt","PWM",143,369,48,65);
    caption(1,"PITCH TO",196,369,54);
    menu("pitchGroup",196,391,54,{"All","1&3","2&4"});
    menu("shapeMain",170,455,98,{"Sine","Saw","Ramp","Square","Steps","Random","S & H"});
    for (int i=0;i<3;i++) {
      int x=i<2 ? 265 : 880, m=i<2 ? 2 : 6, y=i==0 ? 184 : 342;
      menu(cvId(2+4*i),x,y,70,{"DC","Main","Aux","F EG","A EG","F end","A end","Gate","Mod","Vel","Press","Ext L","Ext R","Osc 1","Osc 2","Osc 3","Osc 4","Noise","Pitch"},2*i);
      dial(m,cvId(5+4*i),"ATTEN "+String(i+1),x,y+30,68,60);
      menu(cvId(4+4*i),x,y+107,70,{"Off","Cut 1","Cut 2","Env","VCA 1","VCA 2","Time 1","Time 2","FB 1","FB 2","Mix","Pit 1","Pit 2","Pit 3","Pit 4","Main","Aux"});
    }
    dial(6,"auxRate","LFO RATE",880,185,72,77);
    for (int i=0;i<4;i++) {
      int x=341+i*64;
      dial(3,osc(i)+"Tune",i==0 ? "TUNE" : "FREQ "+String(i+1),x,185,62,74);
      key(syncIds[i],i ? String(i)+" > "+String(i+1) : "SYNC",x,283,59);
      selectorDial(osc(i)+"Range",x,315);
      selectorDial(osc(i)+"Shape",x,369);
      dial(4,osc(i)+"Level","OSC "+String(i+1),616,180+62*i,80,46);
    }
    dial(3,"spread","DETUNE",354,423,75,58);
    dial(3,"tracking","KEY TRACK",436,423,80,58);
    dial(3,"drive","DRIVE",518,423,75,58);
    dial(4,"noise","NOISE",616,428,80,47);
    dial(5,"cutoff","CUTOFF",752,179,112,94);
    dial(5,"res","RES 1",710,289,76,60);
    dial(5,"resB","RES 2",793,289,76,60);
    dial(5,"space","SPACING",710,365,76,58);
    dial(5,"envDepth","ENV AMT",793,365,76,58);
    menu("routing",752,438,155);
    for(int i=0;i<2;i++) {
      int x=951+104*i;
      for(int j=0;j<4;j++) {
        int row=j==2 ? 0 : j==3 ? 2 : j;
        auto *k=dial(7,details[5*i+j].id,StringArray{"ATTACK","DECAY","SUSTAIN","RELEASE"}[j],
                     j==2 ? x+51 : x,185+row*96,50,j==2 ? 265 : 71);
        if(j==2) k->setSliderStyle(Slider::LinearVertical);
      }
    }
    freeTime=dial(8,"timeMs","TIME",1174,185,72,76);
    freeSpacing=dial(8,"offsetMs","SPACING",1249,185,72,76);
    syncTime=dial(8,"division","",1174,185,72,76);
    syncSpacing=dial(8,"echoLeft","",1249,185,72,76);
    syncTime->setTitle("Clocked delay time");
    syncSpacing->setTitle("Left delay division relative to right");
    dial(8,"feedback","FEEDBACK",1174,292,73,70);
    dial(8,"wet","MIX",1249,292,73,70);
    menu("division",1212,390,139);
    freeMenu=menus.getLast();
    clockMenu=menus.add(new ComboBox);
    clockMenu->setTitle("Delay clock source");
    clockMenu->setBounds(freeMenu->getBounds());
    clockMenu->addItemList(delayOptions[1].items,1);
    addChildComponent(clockMenu);
    inputs.push_back(std::make_unique<SourceMenu>(*clockMenu,s.state,"echoClock","delayTapActive",
                     StringArray{"Off","Delay tap"},"Independent"));
    inputs.back()->addClockRows(s.state,4);
    delayTap=key({},"SYNC/TAP",1174,435,74,Colour(0xffffca32));
    delayTap->showPress=false;
    delayTap->setTitle("Delay sync and tap tempo");
    delayTap->setTooltip("Click to toggle sync. Hold for 0.8 seconds and release, then tap three times. Hold again to exit.");
    delayTap->onStateChange=[this] { if(delayTap->isDown()) delayStart=Time::getMillisecondCounterHiRes(); };
    delayTap->onClick=[this] {
      double now=Time::getMillisecondCounterHiRes();
      double held=delayStart>0 ? now-delayStart : 0;
      delayStart=0;
      delayPress(now,held);
    };
    ping=key({},"PING PONG",1249,435,74,Colour(0xff62caff));
    ping->setTitle("Ping pong delay feedback");
    ping->onClick=[this] { set("cross",isPing()?1.f:2.f); refresh(); };
    dial(9,"master","VOLUME",1341,184,90,85);
    bank("vca",9,"VCA MODE",1341,284,{"Env","Split","Drn"});
    bank("voices",9,"VOICES",1341,330,{"1","2","4"});
    multi=key({},"MULTI TRIG",1341,377,89);
    multi->onClick=[this] { set("trigger",raw("trigger")>0 ? 0.f : 1.f); refresh(); };
    dial(9,"fine","FINE TUNE",1341,413,84,66);
    menu("link",752,468,155,{"Res linked","Independent"});
    dial(-1,"glide","GLIDE",53,546,75,76);
    key("arpOn","PLAY",38,645,53,Colour(0xff72eb80));
    key("arpHold","HOLD",91,645,53,Colour(0xff62caff));
    tap=key({},"TAP",144,645,53,Colour(0xffffcd37));
    tap->onStateChange=[this] { if (tap->isDown()) tapStart=Time::getMillisecondCounterHiRes(); };
    tap->onClick=[this] {
      double now=Time::getMillisecondCounterHiRes();
      if (tapStart>0 && now-tapStart>=950) arp.host.onClick();
      else arp.tapAt(now);
      tapStart=0;
      refresh();
    };
    for (auto *k:{&pitch,&wheel}) {
      addAndMakeVisible(k);
      k->setSliderStyle(Slider::LinearVertical);
      k->setTextBoxStyle(Slider::NoTextBox,false,0,0);
      k->getProperties().set("performanceWheel",true);
      k->setRange(k==&pitch ? -8192 : 0,k==&pitch ? 8191 : 127,1);
      k->setBounds(k==&pitch ? 94 : 135,562,38,79);
      k->setTitle(k==&pitch ? "Pitch wheel" : "Mod wheel");
    }
    pitch.onValueChange=[this]{ s.bridge.handleIncomingMidiMessage(nullptr,MidiMessage::pitchWheel(1,8192+int(pitch.getValue()))); };
    pitch.onDragEnd=[this]{ pitch.setValue(0,sendNotificationSync); };
    wheel.onValueChange=[this]{ s.bridge.handleIncomingMidiMessage(nullptr,MidiMessage::controllerEvent(1,1,int(wheel.getValue()))); };
    caption(-1,"PITCH",113,546,43);
    caption(-1,"MOD",154,546,40);
    addAndMakeVisible(depth);
    depth.setSliderStyle(Slider::LinearHorizontal);
    depth.setRange(-100,100,.1);
    depth.setTextBoxStyle(Slider::TextBoxRight,false,66,24);
    depth.setTextValueSuffix("%");
    depth.setTitle("Selected cable depth");
    depth.setBounds(969,59,304,28);
    depth.onDragStart=[this]{ bay.begin(); };
    depth.onValueChange=[this]{ bay.change(float(depth.getValue()*.01)); };
    depth.onDragEnd=[this]{ bay.finish(); };
    addAndMakeVisible(disconnect);
    disconnect.setBounds(1286,58,100,30);
    // Keep the cable run clear of control labels on dense patches.
    for(auto *child:getChildren())
      if(child->getY()>=184 && child->getY()<500)
        child->setTopLeftPosition(child->getX(),child->getY()+32);
    for(auto &l:labels)
      if(l.box.getY()>=170 && l.box.getY()<500) l.box.translate(0,32);
    disconnect.onClick=[this]{bay.change(0); refresh();};
  }
  static constexpr int leds[]{61,170,880,1174};
  std::array<int,10> display{};
  void refresh() {
    bay.refresh(true);
    const int k=bay.slot();
    if (lastSlot!=k || last!=bay.values) {
      lastSlot=k;
      last=bay.values;
      if (!depth.isMouseButtonDown()) depth.setValue(last[k]*100,dontSendNotification);
      depth.setColour(Slider::trackColourId,bay.colors[bay.source]);
      depth.setTooltip(bay.routeHelp(k));
      disconnect.setEnabled(last[k]!=0);
      repaint(0,0,getWidth(),223);
    }
    depth.setEnabled(pending<0);
    disconnect.setEnabled(pending<0 && last[k]!=0);
    arp.setFollowing(s.clockPatched());
    tap->setEnabled(!arp.following);
    tap->light(!arp.following && raw("tapBpm")>=30);
    refreshDelay(Time::getMillisecondCounterHiRes());
    multi->light(raw("trigger")>0);
    if (bay.swinging>=0 || moving) {
      moving=bay.swinging>=0;
      repaint(0,132,getWidth(),91);
    }
    const auto mask=s.panelLights.load();
    for(int j=0;j<4;j++)
      if ((mask^lastLights)&(j==3 ? 56u : 1u<<j)) repaint(leds[j]-10,303,20,20);
    lastLights=mask;
    std::array<int,10> next{sound.span(1),sound.span(2),sound.span(3),
      int(raw("link")),arp.following ? -1 : int(raw("arpClock")),roundToInt(s.arpHz.load()*10),
      s.clockMs.load(),int(raw("echoLeft")),int(s.extended->load()),int(s.wide->load())};
    if (next!=display) {
      display=next;
      for(auto &d:controls) {
        if (d.id=="resB") d.dial->setEnabled(next[3]!=0);
        if (d.id=="arpRate") d.dial->setEnabled(!next[4]);
        if (d.id.endsWith("Tune")) d.dial->setEnabled(sound.span(d.id.substring(3,4).getIntValue()-1)!=0);
        d.dial->updateText();
      }
    }
  }
  void paint(Graphics &g) override {
    g.setColour(base);
    g.fillRect(0,96,getWidth(),getHeight()-96);
    // Folded chassis rails stay clear of the panel hit areas.
    for (int side:{0,getWidth()-6}) {
      ColourGradient rail(Colour(0xff111214),side,0,Colour(0xff090a0b),side+6,0,false);
      rail.addColour(.28,Colour(0xff46474a));
      rail.addColour(.58,Colour(0xff252629));
      g.setGradientFill(rail);
      g.fillRoundedRectangle(float(side),98,6,586,2);
    }
    g.setGradientFill(ColourGradient(Colour(0xff404041),0,534,Colour(0xff080809),0,542,false));
    g.fillRect(9,534,getWidth()-18,9);
    g.setColour(Colour(0xff48171a));
    g.fillRect(188,541,1203,2);
    g.setColour(Colour(0xff08090b));
    g.fillRect(9,680,getWidth()-18,4);
    modulePlate(g,{963,10,431,84},printInk);
    g.setColour(ink);
    g.setFont(FontOptions(17,Font::bold));
    g.drawText(pending>=0 ? bay.src[pending]+"   /   Choose destination" :
               bay.src[bay.source]+"   >   "+bay.dst[bay.target],977,15,409,22,Justification::centredLeft);
    g.setFont(FontOptions(13));
    g.setColour(ink.withAlpha(.8f));
    g.drawText(pending>=0 ? "Click the source again to cancel" : "Drag a plug to rewire or pull a cable up or down for depth",977,36,410,20,Justification::centredLeft);
    for(int m=0;m<10;m++) {
      int w=left[m+1]-left[m]-4;
      auto c=m==0 ? sunPlate : m==3 ? skyPlate : m==5 ? leafPlate : redPlate;
      modulePlate(g,{float(left[m]),float(top),float(w),float(bottom-top)},light(m)?c:printInk);
      g.setFont(panelType(16,.065f,true));
      g.setColour(light(m)?printInk:enamelInk);
      g.drawFittedText(titles[m],left[m]+2,102,w-4,19,Justification::centred,1);
    }
    modulePlate(g,{10,543,168,137},printInk);
    g.setFont(panelType(13,.028f));
    for(auto &l:labels) {
      g.setColour(light(l.section)?printInk:enamelInk.withAlpha(.96f));
      g.drawFittedText(l.text,l.box,Justification::centred,1);
    }
    g.setFont(FontOptions(11.5f,Font::bold));
    g.setColour(light(8)?printInk:ink);
    g.drawFittedText(delayReadout,1138,501,148,22,Justification::centred,1);
    for(int j=0;j<4;j++) {
      float x=leds[j],y=313;
      auto c=j==3 && (lastLights&16) ? Colour(0xffffcf39) :
             j==3 && (lastLights&32) ? Colour(0xff59ff83) : Colour(0xffff3522);
      bool on=lastLights&(1u<<j);
      if(on) {
        g.setGradientFill(ColourGradient(c,x,y,c.withAlpha(0.f),x+10,y,true));
        g.fillEllipse(x-10,y-10,20,20);
      }
      const int lens=!on ? 0 : j==3 && (lastLights&16) ? 2 : j==3 && (lastLights&32) ? 3 : 1;
      g.setOpacity(1.f);
      g.setImageResamplingQuality(Graphics::highResamplingQuality);
      g.drawImage(lenses[lens],Rectangle<float>(x-5,y-5,10,10));
    }
  }
  bool moving=false, pulling=false;
  int origin=-1, held=-1;
  Point<float> tipPosition;
  int socketAt(Point<float> pt) const {
    for(int i=0;i<ports.size();++i)
      if(ports[i]->getBounds().contains(pt.toInt())) return i;
    return -1;
  }
  void drag(int id,Point<float> pt) {
    if(origin<0) {
      bay.refresh(true);
      origin=id;
      held=bay.cableAt(id<6?id:id-6,id<6);
      pending=-1;
    }
    tipPosition=pt;
    repaint();
  }
  void release(Point<float> pt) {
    const int to=socketAt(pt);
    const bool upper=to>=0 && to<6;
    if(to>=0 && (origin<6 || held>=0) && (origin<6 || !upper)) {
      bay.liftingSource=upper;
      bay.lifted=origin<6 && !upper ? -1 : held;
      bay.dragSource=origin<6 ? origin : held/12;
      bay.drop(upper ? to : to-6);
    }
    origin=held=-1;
    refresh();
    repaint();
  }
  float centre(int i) const { return float(ports[i]->getBounds().getCentreX()); }
  // Keep the jacket straight through the sleeve, then round each shoulder.
  static Path drape(float a,float b,float end,float low,float swing) {
    Path p;
    const float span=b-a;
    const float r=std::copysign(std::min(13.f,std::abs(span)*.22f),span);
    const float depth=std::max(low,std::max(169.f,end)+12.f);
    const float y=169.f+(depth-169.f)*.66f;
    const float z=end+(depth-end)*.66f;
    // Put the joins on the line between adjacent handles for continuous tangents.
    const float bias=std::clamp(swing,-.08f*std::abs(span),.08f*std::abs(span));
    const float left=a+span*.32f+bias, right=b-span*.32f+bias;
    auto join=[](float x,float h,float control,float floor,float radius) {
      float weight=std::min(.45f,std::abs(radius)/std::max(1.f,std::abs(control-x)));
      return Point<float>(x+(control-x)*weight,h+(floor-h)*weight);
    };
    auto l=join(a+r,y,left,depth,r), u=join(b-r,z,right,depth,r);
    p.startNewSubPath(a,166);
    p.cubicTo(a,y,a+r,y,l.x,l.y);
    p.cubicTo(left,depth,right,depth,u.x,u.y);
    p.cubicTo(b-r,z,b,z,b,end-3);
    return p;
  }
  Path cablePath(int k) const {
    float a=centre(k/12), b=centre(6+k%12);
    float bend=178.f+std::min(26.f,std::abs(a-b)*.026f)+float((k*7)%14);
    float dx=0;
    if(k==bay.swinging) {
      float t=float((Time::getMillisecondCounterHiRes()-bay.seatedAt)*.001);
      dx=bay.swingX*.4f*std::exp(-12.f*t)*std::cos(24.f*t);
      bend+=9*std::exp(-10.f*t)*std::sin(33.f*t);
    }
    return drape(a,b,169,bend,dx);
  }
  int hit(Point<float> pt) const {
    float range=5.f;
    int id=-1;
    for(int i=0;i<72;i++) if(last[i]) {
      Point<float> nearest;
      cablePath(i).getNearestPoint(pt,nearest);
      float d=nearest.getDistanceFrom(pt);
      if(d<range || (i==lastSlot && d==range)) { range=d; id=i; }
    }
    return id;
  }
  void mouseDown(const MouseEvent &e) override {
    int k=hit(e.position);
    if(k<0 || bay.editing>=0) return;
    pending=-1;
    bay.source=k/12;
    bay.target=k%12;
    bay.select();
    bay.begin();
    pulling=true;
    refresh();
  }
  void mouseDrag(const MouseEvent &e) override {
    if(pulling) { bay.pull(e.getDistanceFromDragStartY(),e.mods.isShiftDown()); refresh(); }
  }
  void mouseUp(const MouseEvent &) override {
    if(pulling) { bay.finish(); pulling=false; refresh(); }
  }
  void paintOverChildren(Graphics &g) override {
    int over=origin<0 ? -1 : socketAt(tipPosition);
    bool add=origin>=0 && origin<6 && (held<0 || over>=6);
    auto plug=[&](float x,float y,Colour c,int pose=0) {
      Graphics::ScopedSaveState save(g);
      g.addTransform(AffineTransform::scale(.72f).translated(x,y));
      bay.plug(g,c,pose);
    };
    std::array<int,18> sleeves{};
    for(int pass=0;pass<2;pass++) for(int k=0;k<72;k++) {
      if (!last[k] || (k==lastSlot)!=bool(pass) || (k==held && !add)) continue;
      PatchPanel::lead(g,bay.colors[k/12],cablePath(k),pass,.77f);
      sleeves[k/12]=sleeves[6+k%12]=k/12+1;
    }
    if(origin>=0 && (held>=0 || add)) {
      int fixed=add ? origin : origin<6 ? 6+held%12 : held/12;
      int src=add ? origin : held/12;
      sleeves[fixed]=src+1;
      auto c=bay.colors[src];
      auto p=drape(centre(fixed),tipPosition.x,tipPosition.y+24,
                   std::max(195.f,tipPosition.y+49),0);
      PatchPanel::lead(g,c,p,true,.77f);
      int pose=7;
      for(int i=origin<6 && held>=0 ? 0 : 6;i<18;++i)
        pose=std::min(pose,PatchPanel::plugPose(tipPosition.getDistanceFrom({centre(i),145.f})/.72f));
      plug(tipPosition.x,tipPosition.y,c,pose);
    }
    for(int i=0;i<18;i++)
      if(sleeves[i]) plug(centre(i),145,bay.colors[sleeves[i]-1]);
  }
};
