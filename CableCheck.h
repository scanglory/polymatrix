// Native editor exercise, including the same socket mouse handlers used live.
void checkCableMove(bool frames) {
  auto require = [](bool ok) {
    if (!ok) throw std::runtime_error("cable move regression");
  };
  Instrument synth;
  Editor ui(synth);
  ui.studio.setToggleState(true, sendNotificationSync);
  auto &bay = ui.bay;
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
  const auto start = jack->getBounds().getCentre().toFloat();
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
  std::cout << "Cable drag, negative depth, moving hit test, settling, undo/redo, cancel and fan-in PASS" << std::endl;
}
