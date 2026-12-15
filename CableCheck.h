void checkInstrumentPanel() {
  Instrument synth;
  synth.prepareToPlay(48000,128);
  Editor ui(synth);
  auto &f=ui.front;
  auto require=[](bool ok,int line=__builtin_LINE()) { if(!ok) throw std::runtime_error("instrument panel regression at line "+std::to_string(line)); };
  {
    auto &keys=ui.keys;
    require(keys.ivory.getWidth()==160 && keys.ebony.getWidth()==112);
    require(ui.skin.fader.getWidth()==176 && ui.skin.tyre.getHeight()==304);
    for(int note=36;note<=84;++note) {
      auto area=keys.getRectangleForKey(note);
      require(area.getWidth()>12 && area.getHeight()>70);
      auto point=Point<int>(roundToInt(area.getCentreX()),roundToInt(area.getBottom()-28));
      auto snapshot=[&] {
        auto image=keys.createComponentSnapshot(keys.getLocalBounds());
        std::array<Colour,45> pixels{};
        int index=0;
        for(int y=-2;y<=2;++y)
          for(int x=-4;x<=4;++x)
            pixels[index++]=image.getPixelAt(point.x+x,point.y+y);
        return pixels;
      };
      auto initial=snapshot();
      ui.state.noteOn(1,note,.75f);
      if(snapshot()==initial) throw std::runtime_error("No depression for note "+std::to_string(note));
      ui.state.noteOff(1,note,0);
      require(snapshot()==initial);
    }
    auto indicator=[](Slider &s,double v) {
      s.setValue(v,dontSendNotification);
      auto image=s.createComponentSnapshot(s.getLocalBounds());
      for(int y=5;y<image.getHeight()-5;++y)
        if(image.getPixelAt(image.getWidth()/2,y).getRed()<90) return y;
      return -1;
    };
    for(auto *slider:{&f.pitch,&f.wheel}) {
      auto initial=slider->getValue();
      int low=indicator(*slider,slider->getMinimum());
      int high=indicator(*slider,slider->getMaximum());
      if(high<0 || low-high<=37) throw std::runtime_error("Wheel positions "+std::to_string(low)+" / "+std::to_string(high));
      slider->setValue(initial,dontSendNotification);
    }
    auto header=panelType(16,.065f,true);
    auto legend=panelType(13,.028f);
    std::cout<<"Panel lettering "<<header.getTypefacePtr()->getName()<<" and "
             <<legend.getTypefacePtr()->getName()<<", "<<f.labels.size()<<" captions, "
             <<"49 key presses and releases, both wheel endpoints PASS"<<std::endl;
  }
  for(auto &lens:f.lenses)
    require(lens.getWidth()==96 && lens.getHeight()==96 && lens.getPixelAt(0,0).isTransparent());
  auto lensPixel=[&](unsigned state) {
    f.lastLights=state;
    auto image=f.createComponentSnapshot({f.leds[3]-10,303,20,20},true,1.f);
    return image.getPixelAt(10,10);
  };
  auto dark=lensPixel(0), ruby=lensPixel(8), amber=lensPixel(24), green=lensPixel(40);
  require(ruby.getRed()>dark.getRed()+60 && ruby.getRed()>ruby.getGreen());
  require(amber.getGreen()>ruby.getGreen() && green.getGreen()>green.getRed());
  f.lastLights=0;
  std::cout<<"Panel lens off, red, amber and green at native scale PASS"<<std::endl;
  auto &atlas=ui.bay.plugs;
  require(atlas.getWidth()==768 && atlas.getHeight()==2048);
  for(int pose=0;pose<8;++pose) {
    require(PatchPanel::plugPose(5.f*pose)==pose);
    for(int x=0;x<768;++x)
      for(int edge:{0,255}) require(atlas.getPixelAt(x,256*pose+edge).getAlpha()==0);
    for(int col=0;col<6;++col)
      require(atlas.getPixelAt(128*col+64,256*pose+152).getAlpha()>240);
  }
  require(PatchPanel::plugPose(500)==7);
  std::cout<<"48 Blender plug tiles, transparent pose boundaries and lift range PASS"<<std::endl;
  for(float end : {-480.f,0.f,480.f})
    for(float height : {-18.f,24.f,81.f})
      for(float sway : {-69.f,0.f,69.f}) {
        Path cable;
        PatchPanel::flex(cable,0,0,end,height,height*.5f,sway);
        Path::Iterator it(cable);
        require(it.next() && it.elementType==Path::Iterator::startNewSubPath);
        require(it.next() && it.elementType==Path::Iterator::cubicTo && it.x1==0 && it.y1>0);
        auto x=2*it.x3-it.x2, y=2*it.y3-it.y2;
        require(it.next() && it.elementType==Path::Iterator::cubicTo);
        require(it.x1==x && it.y1==y && it.x2==end && it.y2<height);
        require(it.x3==end && it.y3==height && !it.next());
      }
  std::cout<<"27 cable positions, continuous tangent and sleeve alignment PASS"<<std::endl;
  require(f.isVisible() && f.ports.size()==18);
  auto layout=[&] { for(auto *child:f.getChildren()) {
    require(child->getBottom()<=690);
    if(child->getY()>=100 && child->getY()<532) require(child->getBottom()<=532);
    for(auto *other:f.getChildren())
      if(child!=other && child->isVisible() && other->isVisible() && child->getBounds().intersects(other->getBounds()))
        throw std::runtime_error("overlap "+child->getBounds().toString().toStdString()+" / "+other->getBounds().toString().toStdString());
  }};
  layout();
  f.patch(2);
  f.patch(12);
  require(synth.depth(30)==.25f);
  f.depth.setValue(-40,sendNotificationSync);
  require(std::abs(synth.depth(30)+.4f)<.0001f);
  auto path=f.cablePath(30);
  require(f.hit(path.getPointAlongPath(path.getLength()*.5f))==30);
  f.drag(12,{f.centre(13),145});
  require(synth.depth(30)!=0);
  f.release({f.centre(13),145});
  require(synth.depth(30)==0 && std::abs(synth.depth(31)+.4f)<.0001f);
  f.drag(2,{f.centre(1),145});
  f.release({f.centre(1),145});
  require(synth.depth(31)==0 && std::abs(synth.depth(19)+.4f)<.0001f);
  f.drag(1,{f.centre(12),145});
  f.release({f.centre(12),145});
  require(synth.depth(18)==.25f && synth.depth(19)!=0);
  f.disconnect.onClick();
  require(synth.depth(18)==0);
  f.patch(13);
  f.disconnect.onClick();
  require(synth.depth(19)==0);
  require(synth.depth(30)==0);
  f.multi->onClick();
  require(f.multi->glow && f.raw("trigger")==1);
  ui.arpPanel.tapAt(1000);
  ui.arpPanel.tapAt(1500);
  f.refresh();
  require(f.tap->glow && f.raw("tapBpm")==120);
  ui.arpPanel.host.onClick();
  f.set("division",5);
  f.set("echoClock",1);
  AudioBuffer<float> audio(2,128);
  audio.clear();
  MidiBuffer midi;
  synth.processBlock(audio,midi);
  f.refresh();
  require(!f.tap->glow && (f.lastLights&47)==47);
  layout();
  auto block=[&] {
    audio.clear();
    midi.clear();
    synth.processBlock(audio,midi);
    f.refresh();
  };
  auto start=Time::getMillisecondCounterHiRes();
  auto ms=f.raw("timeMs"), offset=f.raw("offsetMs");
  f.delayTap->onClick();
  require(!f.raw("division") && !f.delayTap->glow && f.freeTime->isVisible());
  f.set("echoClock",0);
  f.delayPress(start,100);
  require(f.delayTap->glow && f.raw("echoClock")==1 && f.raw("division")==5);
  require(f.syncTime->isVisible() && !f.freeSpacing->isVisible());
  f.syncTime->setValue(3,sendNotificationSync);
  f.syncSpacing->setValue(1,sendNotificationSync);
  require(f.raw("division")==3 && f.raw("echoLeft")==4);
  f.syncTime->setValue(4,sendNotificationSync);
  require(f.raw("echoLeft")==5 && f.syncSpacing->getValue()==1);
  f.syncTime->setValue(3,sendNotificationSync);
  f.set("ember",1);
  f.set("cross",0);
  f.refresh();
  require(f.ping->glow);
  f.ping->onClick();
  require(!f.ping->glow && f.raw("cross")==1);
  f.ping->onClick();
  require(f.ping->glow && f.raw("cross")==2);
  f.delayPress(start,800);
  require(f.armingTap && !f.tapped());
  f.delayPress(start+10,30);
  f.delayPress(start+410,30);
  require(!f.tapped() && f.delayTap->getButtonText()=="TAP 2/3");
  f.delayPress(start+810,30);
  require(f.tapped() && !f.armingTap && f.raw("delayBpm")==150);
  block();
  require(synth.clockMs==200 && synth.leftMs==300 && (f.lastLights&48u)==0);
  require(f.delayTap->glow && f.clockMenu->getSelectedId()==5);
  require(f.delayReadout=="L 300   R 200 ms");
  if(File::getCurrentWorkingDirectory().getChildFile("build").isDirectory()) {
    auto stream=File::getCurrentWorkingDirectory().getChildFile("build/Delay-Panel.png").createOutputStream();
    require(stream!=nullptr);
    stream->setPosition(0);
    stream->truncate();
    require(PNGImageFormat().writeImageToStream(ui.createComponentSnapshot({1131,96,162,441},true,2),*stream));
  }
  int red=0,yellow=0;
  for(int i=0;i<300;++i) {
    auto prev=f.lastLights;
    block();
    auto rising=f.lastLights & ~prev;
    red+=bool(rising&8u);
    yellow+=bool(rising&64u);
  }
  require(red==4 && yellow==2);
  f.delayPress(start+1700,850);
  block();
  require(!f.tapped() && !f.raw("division") && !f.raw("delayTapActive"));
  require(f.freeTime->isVisible() && f.freeSpacing->isVisible() && !f.syncTime->isVisible());
  require(f.raw("timeMs")==ms && f.raw("offsetMs")==offset);
  f.set("longDelay",1);
  block();
  require(f.freeTime->isEnabled() && f.freeSpacing->isEnabled());
  f.set(clockRowId(4),2);
  f.delayPress(start+1800,10);
  require(f.raw(clockRowId(4))==2 && f.raw("division")==3);
  block();
  require(f.delayReadout=="Waiting for clock" && f.clockMenu->getSelectedId()==7);
  f.clockMenu->setSelectedId(2,sendNotificationSync);
  block();
  require(!f.raw(clockRowId(4)) && f.raw("echoClock")==1 && synth.clockMs>0);
  f.syncSpacing->setValue(0,sendNotificationSync);
  block();
  require(synth.leftMs==synth.clockMs && f.raw("echoLeft")==3);
  layout();
  std::cout<<"Delay free, sync, independent tap, 150 BPM lights, left 300 / right 200 ms, Ping Pong and utility source PASS"<<std::endl;
  for(auto &c:f.controls)
    if(c.id=="cutoff") {
      c.dial->setValue(800,sendNotificationSync);
      require(std::abs(ui.knobs[0].getValue()-800)<.1);
      ui.knobs[0].setValue(500,sendNotificationSync);
      require(std::abs(c.dial->getValue()-500)<.1);
    }
  std::cout<<"Panel bounds, shared cutoff, signed cable, tap, trigger and clock lights PASS"<<std::endl;
}
// Capture a patch gesture with live processor clocks at 60 frames per second.
void renderFrontGesture() {
  Instrument synth;
  synth.prepareToPlay(48000,800);
  Editor ui(synth);
  auto &f=ui.front;
  auto &b=ui.bay;
  f.set("arpOn",1);
  f.set("arpHold",1);
  f.set("tapBpm",140);
  f.set("trigger",1);
  f.set("division",3);
  f.set("echoClock",1);
  f.set("syncEnable",1);
  f.set("sync12",1);
  for(int k:{29,46,59,19,6}) {
    b.source=k/12;
    b.target=k%12;
    b.change(k==19 ? -.4f : .35f);
  }
  auto *port=f.ports[12];
  auto start=port->getBounds().getCentre().toFloat();
  auto end=f.ports[8]->getBounds().getCentre().toFloat();
  auto mouse=[&](Point<float> point) {
    auto offset=port->getPosition().toFloat();
    return MouseEvent(Desktop::getInstance().getMainMouseSource(),point-offset,
        ModifierKeys(ModifierKeys::leftButtonModifier),1,0,0,0,0,port,port,
        Time(),start-offset,Time(),1,point!=start);
  };
  auto dir=File::getCurrentWorkingDirectory().getChildFile("build/front-frames");
  dir.createDirectory();
  AudioBuffer<float> audio(2,800);
  MidiBuffer midi;
  for(int i=0;i<144;i++) {
    audio.clear();
    midi.clear();
    synth.processBlock(audio,midi);
    f.refresh();
    if(i==18) static_cast<Component*>(port)->mouseDown(mouse(start));
    if(i>18 && i<=84) {
      float t=(i-18)/66.f;
      auto pt=start+(end-start)*(t*t*(3-2*t));
      pt.y+=72*std::sin(t*MathConstants<float>::pi);
      port->mouseDrag(mouse(pt));
    }
    if(i==85) port->mouseUp(mouse(end));
    if(i>=85) {
      b.seatedAt=Time::getMillisecondCounterHiRes()-(i-85)*1000./60;
      b.settle((i-85)/60.f);
    }
    if(std::abs(synth.depth(i<85 ? 6 : 2)-.35f)>.0001f || synth.depth(i<85 ? 2 : 6)!=0)
      throw std::runtime_error("front plug release");
    auto write=[&](File file,Rectangle<int> box,float zoom) {
      auto stream=file.createOutputStream();
      if(!stream) throw std::runtime_error("front capture file");
      stream->setPosition(0);
      stream->truncate();
      if(!PNGImageFormat().writeImageToStream(ui.createComponentSnapshot(box,true,zoom),*stream))
        throw std::runtime_error("front capture image");
    };
    if(i==0) write(dir.getSiblingFile("Live-Panel.png"),ui.getLocalBounds(),2);
    write(dir.getChildFile(String(i).paddedLeft('0',3)+".png"),{0,96,1400,232},1.5f);
  }
  std::cout<<"Front socket mouse drag and processor light capture PASS"<<std::endl;
}

// Native editor exercise, including the same socket mouse handlers used live.
void checkCableMove(bool frames) {
  auto require = [](bool ok) {
    if (!ok) throw std::runtime_error("cable move regression");
  };
  Instrument synth;
  Editor ui(synth);
  ui.studio.setToggleState(true, sendNotificationSync);
  checkInstrumentPanel();
  if(frames) renderFrontGesture();
  auto &bay = ui.bay;
  for (int id=0; id<72; ++id) {
    const auto empty = bay.routeHelp(id);
    require(empty.contains(bay.src[id/12]) && empty.contains(bay.dst[id%12]));
    bay.values[id] = .5f;
    const auto positive = bay.routeHelp(id);
    bay.values[id] = -.5f;
    const auto negative = bay.routeHelp(id);
    bay.values[id] = 0;
    require(positive.contains("+50.0%") && negative.contains("-50.0%"));
    require(positive.fromFirstOccurrenceOf("\n",false,false) !=
            negative.fromFirstOccurrenceOf("\n",false,false));
  }
  std::cout << "72 patch routes with both polarities and unpatched previews PASS" << std::endl;
  bay.source = 2;
  bay.target = 5;
  bay.change(.38f);
  bay.source = 4;
  bay.target = 11;
  bay.change(.5f);
  bay.source = 0;
  bay.target = 2;
  bay.change(-.44f);
  bay.clearHistory();
  auto* jack = bay.jacks[8];
  auto start = jack->getBounds().getCentre().toFloat();
  const auto end = bay.jacks[14]->getBounds().getCentre().toFloat();
  auto event = [&](Point<float> p) {
    auto offset = jack->getPosition().toFloat();
    return MouseEvent(Desktop::getInstance().getMainMouseSource(),p-offset,
                      ModifierKeys(ModifierKeys::leftButtonModifier),1,0,0,0,0,
                      jack,jack,Time(),start-offset,Time(),1,p!=start);
  };
  auto dir = File::getCurrentWorkingDirectory().getChildFile("build/cable-frames");
  int count = 0;
  auto capture = [&] {
    if (!frames) return;
    dir.createDirectory();
    auto file = dir.getChildFile(String(count++).paddedLeft('0',3)+".png");
    auto stream = file.createOutputStream();
    require(stream != nullptr);
    stream->setPosition(0);
    stream->truncate();
    auto image = ui.createComponentSnapshot({0,268,960,302},true,1.5f);
    require(PNGImageFormat().writeImageToStream(image,*stream));
  };
  for (int i=0; i<18; ++i) capture();
  jack->mouseDown(event(start));
  for (int i=1; i<=48; ++i) {
    float t = i/48.f;
    auto point = start + (end-start)*(t*t*(3-2*t));
    point.y -= 54.f*std::sin(t*MathConstants<float>::pi);
    jack->mouseDrag(event(point));
    require(synth.depth(2)==-.44f && synth.depth(8)==0);
    capture();
  }
  jack->mouseUp(event(end));
  require(bay.swinging==8 && synth.depth(2)==0 && synth.depth(8)==-.44f && bay.past.size()==1);
  auto center = [&] { return bay.paths[8].getPointAlongPath(bay.paths[8].getLength()*.5f); };
  auto displaced = center();
  for (int i=0; i<54; ++i) {
    bay.settle(i/60.f);
    require(bay.hitCable(center())==8);
    capture();
  }
  require(bay.swinging==-1 && center().getDistanceFrom(displaced)>5);
  // Move the source end of the same cable, without changing the target.
  auto dragFrom = [&](int from, int to, bool animate) {
    jack = bay.jacks[from];
    start = jack->getBounds().getCentre().toFloat();
    auto landing = bay.jacks[to]->getBounds().getCentre().toFloat();
    jack->mouseDown(event(start));
    for (int i=1; i<=48; ++i) {
      float t = i/48.f;
      auto point = start + (landing-start)*(t*t*(3-2*t));
      point.y += 41.f*std::sin(t*MathConstants<float>::pi);
      jack->mouseDrag(event(point));
      if (animate) {
        require(synth.depth(8)==-.44f && synth.depth(44)==0);
        capture();
      }
    }
    jack->mouseUp(event(landing));
  };
  dragFrom(0,3,true);
  require(synth.depth(8)==0 && synth.depth(44)==-.44f && bay.past.size()==2);
  require(bay.seatedSource && bay.swinging==44 && bay.slot()==44);
  for (int i=0; i<72; ++i) {
    bay.settle(i/60.f);
    capture();
  }
  MemoryBlock state;
  synth.getStateInformation(state);
  auto restored = std::make_unique<Instrument>();
  restored->setStateInformation(state.getData(),int(state.getSize()));
  require(restored->depth(44)==-.44f && restored->depth(8)==0 && restored->depth(2)==0);
  bay.replay(false);
  require(synth.depth(44)==0 && synth.depth(8)==-.44f);
  bay.replay(true);
  require(synth.depth(44)==-.44f && synth.depth(8)==0);
  bay.replay(false);
  bay.replay(false);
  require(synth.depth(2)==-.44f && synth.depth(8)==0);
  bay.replay(true);
  require(synth.depth(2)==0 && synth.depth(8)==-.44f);
  for (int dest : {-1,8,5}) {
    bay.dragSource=0;
    bay.lifted=8;
    if (dest==5) {
      bay.target=5;
      bay.change(.7f);
    }
    bay.drop(dest);
    require(synth.depth(8)==-.44f && bay.lifted==-1);
  }
  require(synth.depth(5)==.7f && synth.depth(29)==.38f && synth.depth(59)==.5f);
  bay.source=1;
  require(bay.cableAt(5)==-1);
  bay.source=2;
  require(bay.cableAt(5)==29);
  // One source now drives both Drive and Res 1. With neither selected,
  // lifting it must leave both in place. A downward drag still adds a send.
  bay.target=7;
  require(bay.cableAt(0,true)==-1);
  dragFrom(0,1,false);
  require(synth.depth(5)==.7f && synth.depth(8)==-.44f && synth.depth(17)==0);
  dragFrom(0,13,false);
  require(synth.depth(7)==.25f && synth.depth(8)==-.44f && synth.depth(5)==.7f);
  bay.target=5;
  dragFrom(0,2,false);
  require(synth.depth(29)==.38f && synth.depth(5)==.7f);
  bay.target=8;
  dragFrom(0,1,false);
  require(synth.depth(20)==-.44f && synth.depth(8)==0 && synth.depth(5)==.7f && synth.depth(7)==.25f);
  bay.replay(false);
  require(synth.depth(8)==-.44f && synth.depth(20)==0);
  std::cout << "Source drag, signed depth, state restore, fan-out and occupied socket protection PASS" << std::endl;
  std::cout << "Cable drag, negative depth, moving hit test, settling, undo/redo, cancel and fan-in PASS" << std::endl;
}
