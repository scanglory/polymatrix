#pragma once
inline void panelCheck(AudioPluginFormatManager &manager,
                       const PluginDescription &desc) {
  using Row = std::array<int, 2>;
  const std::array<std::pair<int, const char *>, 11> knobs{
      {{3, "Main rate"},
       {5, "Glide"},
       {8, "Arp rate"},
       {9, "Noise high pass"},
       {12, "Delay time"},
       {13, "Delay spacing"},
       {14, "Swing"},
       {15, "Arp gate"},
       {16, "Osc 2 tune"},
       {17, "Osc 3 tune"},
       {18, "Osc 4 tune"}}};
  for (int block : {127, 512}) {
    auto create = [&] {
      String err;
      auto p = manager.createPluginInstance(desc, 48000, block, err);
      check(bool(p), "panel host");
      p->prepareToPlay(48000, block);
      return p;
    };
    auto p = create();
    auto set = [](auto &target, String name, float value) {
      for (auto *x : target->getParameters())
        if (x->getName(64) == name) {
          x->setValueNotifyingHost(value);
          return;
        }
      throw std::runtime_error(name.toStdString());
    };
    MidiBuffer midi;
    AudioBuffer<float> x(2, block);
    auto expect = [&](std::vector<Row> wanted, const char *label) {
      x.clear();
      p->processBlock(x, midi);
      std::vector<Row> got;
      for (auto event : midi) {
        auto msg = event.getMessage();
        check(event.samplePosition == 0 && msg.isController() &&
                  msg.getChannel() == 9,
              "CC routing");
        got.push_back({msg.getControllerNumber(), msg.getControllerValue()});
      }
      midi.clear();
      if (got != wanted) {
        std::cerr << label << " observed ";
        for (auto r : got)
          std::cerr << r[0] << "=" << r[1] << " ";
        std::cerr << std::endl;
      }
      check(got == wanted, label);
      return got;
    };
    set(p, "MIDI output channel", 8.f / 15);
    set(p, "Main rate", .5f);
    expect({}, "off");
    for (int bits : {7, 14}) {
      set(p, "Panel CC output", bits == 7 ? .5f : 1);
      expect({}, "silent enable");
      for (auto [cc, name] : knobs) {
        for (int value : {127, 0, 127}) {
          set(p, name, value / 127.f);
          std::vector<Row> expected{{cc, value}};
          if (bits == 14)
            expected.push_back({cc + 32, value});
          if (cc == 5)
            expected.push_back({65, value});
          expect(expected, name);
          expect({}, "duplicate");
        }
      }
      for (auto [cc, name] : knobs)
        set(p, name, 0);
      std::vector<Row> zeros;
      for (auto [cc, name] : knobs) {
        zeros.push_back({cc, 0});
        if (bits == 14)
          zeros.push_back({cc + 32, 0});
      }
      zeros.push_back({65, 0});
      expect(zeros, "simultaneous controls");
      set(p, "Osc 2 tune", .5f + 1.f / 2400);
      std::vector<Row> wanted{{16, 64}};
      if (bits == 14)
        wanted.push_back({48, 6});
      auto captured = expect(wanted, "one cent from minimum");
      String csv;
      for (auto row : captured)
        csv << row[0] << "," << row[1] << "\n";
      auto path = File::getCurrentWorkingDirectory().getChildFile(
          "build/Panel-" + String(bits) + ".csv");
      if (block == 127)
        check(path.replaceWithText(csv), "CC capture");
      else
        check(path.loadFileAsString() == csv.replace("\n", "\r\n") ||
                  path.loadFileAsString() == csv,
              "CC block-size mismatch");
      set(p, "Osc 2 tune", 0);
      expect(bits == 7 ? std::vector<Row>{{16, 0}}
                       : std::vector<Row>{{16, 0}, {48, 0}},
             "reset knob");
    }
    set(p, "Osc 2 tune", .5f);
    expect({{16, 64}, {48, 0}}, "14-bit center");
    set(p, "Osc 2 tune", .5f + 1.f / 2400);
    expect({{16, 64}, {48, 6}}, "one cent");
    auto change = [&](String name, float position, int cc, int value) {
      set(p, name, position);
      expect({{cc, value}}, name.toRawUTF8());
    };
    change("Hold keys", 1, 69, 127);
    change("Arpeggiator", 1, 73, 127);
    for (int i = 0; i < 4; i++) {
      String name = "Osc " + String(i + 1) + " range";
      change(name, .25f, 74 + i, 16);
      change(name, .5f, 74 + i, 48);
      change(name, .75f, 74 + i, 80);
      change(name, 1, 74 + i, 112);
      set(p, name, 0);
      expect({}, "32 ft unsupported");
    }
    change("Hard sync", 1, 80, 127);
    change("Sync 1 to 2", 1, 81, 127);
    change("Sync 2 to 3", 1, 82, 127);
    change("Sync 3 to 4", 1, 83, 127);
    change("Glide type", .5f, 85, 0);
    change("Glide type", 1, 85, 127);
    change("Glide type", 0, 85, 64);
    change("Gated glide", 1, 86, 127);
    change("Legato glide", 1, 87, 127);
    change("Feedback path", 1, 88, 127);
    change("Clock", 1, 89, 127);
    change("Unipolar square", 1, 90, 0);
    change("Pattern", 1.f / 12, 91, 64);
    change("Direction", 1, 92, 127);
    change("Pattern", 5.f / 12, 93, 64);
    change("Pattern", 1, 93, 127);
    change("Voice mode", 0, 94, 0);
    change("Trigger", 1, 95, 127);
    MemoryBlock saved;
    p->getStateInformation(saved);
    set(p, "MIDI output channel", 1);
    expect({}, "silent channel change");
    p->setStateInformation(saved.getData(), int(saved.getSize()));
    expect({}, "silent state load");
    set(p, "Arp gate", 1);
    expect({{15, 127}, {47, 127}}, "restored send");
    std::cout << block
              << " frames panel CC map, silent enable/recall, filters and "
                 "14-bit travel PASS"
              << std::endl;
    for (int bits : {7, 14}) {
      // Compare one host block containing a switch with two blocks split at
      // exactly that sample. The reference uses ordinary parameter automation.
      auto live=create(), split=create();
      set(live,"Panel CC input",bits==7 ? .5f : 1);
      set(live,"Panel CC output",1);
      set(live,"MIDI input channel",5.f/16);
      AudioBuffer<float> a(2,block), b(2,block);
      auto run=[&](int cc,int value,const char *name,float position) {
        constexpr int at=73;
        MidiBuffer incoming, before, after;
        if(cc==0) {
          for(int n : {48,55,60,64,72}) {
            auto note=MidiMessage::noteOn(5,n,uint8_t(101));
            incoming.addEvent(note,n-45);
            before.addEvent(note,n-45);
          }
        } else {
          incoming.addEvent(MidiMessage::controllerEvent(4,cc,127-value),8);
          incoming.addEvent(MidiMessage::controllerEvent(5,cc,value),at);
          if(cc==95) {
            auto note=MidiMessage::noteOn(5,66,uint8_t(90));
            incoming.addEvent(note,at+11);
            after.addEvent(note,11);
          }
        }
        a.clear(); b.clear();
        live->processBlock(a,incoming);
        check(incoming.isEmpty(),"switch immediate echo");
        AudioBuffer<float> prefix(b.getArrayOfWritePointers(),2,0,at);
        AudioBuffer<float> suffix(b.getArrayOfWritePointers(),2,at,block-at);
        split->processBlock(prefix,before);
        if(cc) set(split,name,position);
        split->processBlock(suffix,after);
        for(int pass=0;pass<3;++pass) {
          if(pass) {
            a.clear(); b.clear();
            live->processBlock(a,incoming);
            split->processBlock(b,after);
            check(incoming.isEmpty(),"switch delayed echo");
          }
          for(int ch=0;ch<2;++ch)
            for(int n=0;n<block;++n)
              if(a.getSample(ch,n)!=b.getSample(ch,n)) {
                std::cerr<<"Switch "<<cc<<" value "<<value<<" pass "<<pass<<" sample "<<n<<std::endl;
                check(false,"switch vs sample split");
              }
        }
      };
      run(0,0,"",0);
      run(94,43,"Voice mode",.5f);
      run(94,42,"Voice mode",0);
      run(94,85,"Voice mode",1);
      run(95,64,"Trigger",1);
      run(95,63,"Trigger",0);
      run(74,31,"Osc 1 range",.25f);
      run(75,64,"Osc 2 range",.75f);
      run(76,96,"Osc 3 range",1);
      run(77,0,"Osc 4 range",.25f);
      run(80,64,"Hard sync",1);
      run(81,127,"Sync 1 to 2",1);
      run(82,64,"Sync 2 to 3",1);
      run(83,95,"Sync 3 to 4",1);
      run(85,0,"Glide type",.5f);
      run(86,64,"Gated glide",1);
      run(87,127,"Legato glide",1);
      run(88,64,"Feedback path",1);
      run(89,127,"Clock",5.f/6);
      run(90,63,"Unipolar square",1);
      run(94,84,"Voice mode",.5f);
      std::cout<<block<<" frames "<<bits<<" bit, 16 switches at sample 73, five held keys, direct automation null and no echo PASS"<<std::endl;
      auto source = create(), dest = create(), reference = create();
      set(source, "Panel CC output", bits == 7 ? .5f : 1);
      set(source, "MIDI output channel", 4.f / 15);
      set(dest, "Panel CC input", bits == 7 ? .5f : 1);
      set(dest, "Panel CC output", 1);
      set(dest, "MIDI input channel", 5.f / 16);
      AudioBuffer<float> y(2, block);
      float peak = 0;
      for (int i = 0; i < 140; ++i) {
        x.clear();
        y.clear();
        midi.clear();
        if (i == 1 || i == 36 || i == 100) {
          float value = i == 1 ? .25f : i == 36 ? .75f : .5f;
          set(source, "Osc 2 tune", value);
          set(source, "Delay time", value);
          const int max = bits == 7 ? 127 : 16383;
          float exact = std::round(value * max) / max;
          set(reference, "Osc 2 tune", exact);
          set(reference, "Delay time", exact);
        }
        source->processBlock(x, midi);
        check(midi.getNumEvents() ==
                  ((i == 1 || i == 36 || i == 100) ? (bits == 7 ? 2 : 4) : 0),
              "live CC count");
        MidiBuffer ref;
        if (i == 2) {
          auto note = MidiMessage::noteOn(5, 48, uint8_t(104));
          midi.addEvent(note, 7);
          ref.addEvent(note, 7);
        }
        if (i == 40) {
          midi.addEvent(MidiMessage::controllerEvent(4, 16, 0), 0);
          midi.addEvent(MidiMessage::controllerEvent(4, 48, 0), 0);
        }
        x.clear();
        dest->processBlock(x, midi);
        check(midi.isEmpty(), "received controls echoed");
        reference->processBlock(y, ref);
        for (int ch = 0; ch < 2; ++ch)
          for (int n = 0; n < block; ++n) {
            if (x.getSample(ch, n) != y.getSample(ch, n)) {
              std::cerr << "CC audio mismatch " << bits << " bits frame "
                        << i * block + n << " " << x.getSample(ch, n) << " vs "
                        << y.getSample(ch, n) << std::endl;
              check(false, "MIDI knob vs parameter");
            }
          }
        peak = std::max(peak, x.getMagnitude(0, block));
      }
      check(peak > .001f, "silent CC comparison");
      std::cout << block << " frames " << bits
                << " bit linked instances, channel filter, no echo and direct "
                   "automation null PASS"
                << std::endl;
    }
  }
}

// Preserve each MIDI controller offset when preparing listening examples.
inline void voiceSwitchCheck(AudioPluginFormatManager &manager,const PluginDescription &desc) {
  auto dir=File::getCurrentWorkingDirectory().getChildFile("build/turnaround");
  auto score=dir.getChildFile("Turnaround.mid").createInputStream();
  MidiFile song;
  check(score && song.readFrom(*score),"voice switch MIDI");
  song.convertTimestampTicksToSeconds();
  for(int rate : {44100,48000,96000}) {
    MidiBuffer notes;
    int switches=0, first=rate;
    for(int track=0;track<song.getNumTracks();++track)
      for(auto *event : *song.getTrack(track)) {
        auto &msg=event->message;
        const int at=roundToInt(msg.getTimeStamp()*rate);
        if(msg.isControllerOfType(94)) {
          ++switches;
          first=std::min(at,first);
        } else if(!msg.isNoteOnOrOff()) continue;
        notes.addEvent(msg,at);
      }
    check(switches==3,"voice switch controller count");
    const int length=rate*15/4;
    auto render=[&](String name,int size) {
      String err;
      auto p=manager.createPluginInstance(desc,rate,size,err);
      check(bool(p),"voice switch instance");
      p->prepareToPlay(rate,size);
      MemoryBlock preset;
      check(dir.getChildFile("Turnaround "+name+".vstpreset").loadFileAsData(preset)
            && p->getVST3Client()->setPreset(preset),"voice switch preset");
      std::vector<float> samples;
      for(int at=0;at<length;at+=size) {
        AudioBuffer<float> block(2,std::min(size,length-at));
        block.clear();
        MidiBuffer midi;
        midi.addEvents(notes,at,block.getNumSamples(),-at);
        p->processBlock(block,midi);
        for(int n=0;n<block.getNumSamples();++n)
          for(int ch=0;ch<2;++ch) samples.push_back(block.getSample(ch,n));
      }
      check(dir.getChildFile(name+String(rate)+"-"+String(size)+".f32")
                 .replaceWithData(samples.data(),samples.size()*sizeof(float)),"voice switch export");
      return samples;
    };
    auto fixed=render("Fixed",127), moving=render("Moving",127);
    check(fixed==render("Fixed",512) && moving==render("Moving",512),"CC94 block dependence");
    auto mismatch=std::mismatch(fixed.begin(),fixed.end(),moving.begin());
    int onset=int(mismatch.first-fixed.begin())/2;
    check(onset>=first && onset<first+128,"CC94 event timing");
    std::cout<<rate<<" Hz CC94 at "<<first<<" first audio difference "<<onset
             <<" 127/512 exact PASS"<<std::endl;
  }
}
