#pragma once
#include <fstream>
// Process real stereo audio through the two separate filter inputs.
// Only the main and final output pair are enabled, exercising compact bus maps.
inline void externalCheck(AudioPluginFormatManager &manager,
                          const PluginDescription &desc) {
  constexpr int frames = 360000;
  std::vector<float> src(frames * 2), reference(frames * 2);
  std::ifstream in("build/drums.f32", std::ios::binary);
  check(bool(in.read(reinterpret_cast<char *>(src.data()),
                     src.size() * sizeof(float))),
        "drum input");
  for (int pass = 0; pass < 2; pass++) {
    String err;
    auto p = manager.createPluginInstance(desc, 48000, 512, err);
    check(p != nullptr, "external instance");
    auto layout = p->getBusesLayout();
    layout.inputBuses.getReference(0) = AudioChannelSet::stereo();
    layout.outputBuses.getReference(6) = AudioChannelSet::stereo();
    check(p->setBusesLayout(layout) && p->getTotalNumOutputChannels() == 4,
          "sparse outputs");
    p->setRateAndBufferSizeDetails(48000, 512);
    p->prepareToPlay(48000, 512);
    auto adjust = [&](String name, float n) {
      for (auto *v : p->getParameters())
        if (v->getName(64) == name) {
          v->setValueNotifyingHost(n);
          return;
        }
      throw std::runtime_error(name.toStdString());
    };
    adjust("VCF 1 input", 2.f / 8);
    adjust("VCF 2 input", 3.f / 9);
    adjust("VCA mode", 1);
    adjust("Volume", pass ? 0 : 1);
    adjust("Delay", .27f);
    adjust("Delay circuit", 1);
    adjust("Feedback path", 1);
    adjust("Delay source", 1.f / 3);
    adjust("Tapped tempo", 128.f / 300);
    adjust("Clock", 4.f / 6);
    adjust("Left division", .5f);
    adjust("Feedback", .26f / .92f);
    adjust("Resonance", .48f);
    adjust("Aux cutoff", .66f);
    int block = pass ? 127 : 512;
    for (int n = 0; n < frames; n += block) {
      int length = std::min(block, frames - n);
      AudioBuffer<float> b(4, length);
      b.clear();
      MidiBuffer midi;
      for (int i = 0; i < length; i++)
        for (int ch = 0; ch < 2; ch++)
          b.setSample(ch, i, src[(n + i) * 2 + ch]);
      p->processBlock(b, midi);
      for (int i = 0; i < length; i++)
        for (int ch = 0; ch < 2; ch++) {
          auto &item = reference[(n + i) * 2 + ch];
          if (!pass)
            item = b.getSample(ch, i);
          check(std::isfinite(item) && item == b.getSample(ch + 2, i),
                "pre-volume mismatch");
          if (pass)
            check(b.getSample(ch, i) == 0, "main mute");
        }
    }
    p->releaseResources();
  }
  check(*std::max_element(reference.begin(), reference.end()) > .01f,
        "silent drums");
  std::ofstream out("build/filtered.f32", std::ios::binary);
  check(bool(out.write(reinterpret_cast<char *>(reference.data()),
                       reference.size() * sizeof(float))),
        "drum output");
  std::cout << "Stereo external drums, no MIDI, sparse buses, main muted, "
               "identical pre-volume at 512 and 127 frames PASS"
            << std::endl;
}
