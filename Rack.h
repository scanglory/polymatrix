#pragma once
constexpr Detail fxDials[] = {{"fxWeight", "Weight", 0, 1, 0, 1},
                              {"fxBite", "Bite", 0, 1, 0, 1},
                              {"fxMotion", "Motion FX", 0, 1, 0, 1},
                              {"fxSpace", "Bloom", 0, 1, 0, 1},
                              {"fxSub", "Octave sub", 0, 1, 0, 1},
                              {"fxLow", "Low drive", 0, 1, 0, 1},
                              {"fxHigh", "High drive", 0, 1, 0, 1},
                              {"fxComp", "Compress", 0, 1, 0, 1},
                              {"fxFreq", "Bell Hz", 40, 15000, 1100, .28f},
                              {"fxGain", "Bell gain", -12, 12, 0, 1},
                              {"fxQ", "Bell Q", .3f, 6, 1, .5f},
                              {"fxChorus", "Chorus", 0, 1, 0, 1},
                              {"fxRoom", "Reverb", 0, 1, 0, 1},
                              {"fxWidth", "Stereo width", 0, 2, 1, 1},
                              {"fxClip", "Soft clip", 0, 1, 0, 1},
                              {"fxTrim", "Output trim", -24, 6, 0, 1}};
struct Rack {
  using Values = std::array<float, std::size(fxDials)>;
  Values v{};
  float rate, smooth, split, attack, release,
      phase = 0, subLow = 0, sub = 0, div = 1, env = 0, comp = 0, blend = 0;
  float dc = 0;
  bool rising = false;
  std::array<float, 2> low{}, z1{}, z2{};
  std::array<std::vector<float>, 2> line;
  int cursor = 0;
  Reverb verb;
  BassAnchor anchor;
  explicit Rack(double sr) : rate(float(sr)) {
    auto coeff = [&](float seconds) {
      return 1.f - std::exp(-1.f / (seconds * rate));
    };
    smooth = coeff(.008f);
    split = coeff(1.f / (6.283185f * 180));
    attack = coeff(.003f);
    release = coeff(.1f);
    for (auto &l : line)
      l.resize(int(rate * .04f) + 4);
    Reverb::Parameters p;
    p.dryLevel = 0;
    p.wetLevel = .4f;
    p.roomSize = .68f;
    p.damping = .48f;
    verb.setParameters(p);
    verb.setSampleRate(sr);
    verb.reset();
    for (size_t i = 0; i < v.size(); ++i)
      v[i] = fxDials[i].initial;
  }
  void clear() {
    anchor = {};
    verb.reset();
    for (auto &l : line)
      std::fill(l.begin(), l.end(), 0.f);
    low = {};
    z1 = {};
    z2 = {};
    dc = phase = subLow = sub = env = comp = 0;
    div = 1;
    rising = false;
    cursor = 0;
  }
  void process(float &l, float &r, const Values &target, float enabled,
               int bassMode = 0) {
    if (!enabled && blend == 0) {
      v = target;
      return;
    }
    blend += std::clamp(float(enabled) - blend, -200.f / rate, 200.f / rate);
    if (blend == 0) {
      clear();
      return;
    }
    for (size_t i = 0; i < v.size(); ++i)
      v[i] += smooth * (target[i] - v[i]);
    auto unit = [](float x) { return std::min(1.f, x); };
    float weight = v[0], bite = v[1], motion = v[2], bloom = v[3];
    float subMix = unit(v[4] + .35f * weight), bass = unit(v[5] + .7f * weight),
          air = unit(v[6] + .8f * bite);
    float squeeze = unit(v[7] + .3f * weight),
          chorus = unit(v[11] + .65f * motion),
          room = unit(v[12] + .65f * bloom);
    float width = std::min(2.f, v[13] + .4f * motion + .28f * bloom),
          clip = unit(v[14] + .4f * bite);
    float x[2] = {l, r};
    for (int c = 0; c < 2; ++c)
      low[c] += split * (x[c] - low[c]);
    // Divide the filtered mono fundamental with hysteresis. Envelope follows
    // input.
    float mid = .5f * (low[0] + low[1]);
    subLow += split * (mid - subLow);
    env +=
        (std::abs(subLow) > env ? attack : release) * (std::abs(subLow) - env);
    float threshold = std::max(.0001f, env * .25f);
    if (!rising && subLow > threshold) {
      rising = true;
      div = -div;
    }
    if (subLow < -threshold)
      rising = false;
    sub += .35f * split * (div * env - sub);
    dc += 50.f / rate * (sub - dc);
    // State-variable bell filter, recalculated during automation.
    float a = std::pow(10.f, v[9] / 40.f),
          g = std::tan(3.14159265f * std::min(.43f, v[8] / rate)),
          k = 1.f / (v[10] * a);
    float h = 1.f / (1 + g * (g + k));
    auto saturate = [](float y, float mix) {
      return mix == 0 ? y
                      : y + mix * (.21f * std::tanh(y * (5 + 23 * mix)) - y);
    };
    for (int c = 0; c < 2; c++) {
      float y = x[c];
      if (bass > 0 || air > 0)
        y = saturate(low[c], bass) + saturate(y - low[c], air);
      y += subMix * (sub - dc);
      float b = h * (z1[c] + g * (y - z2[c])), lp = z2[c] + g * b;
      z1[c] = 2 * b - z1[c];
      z2[c] = 2 * lp - z2[c];
      x[c] = y + k * (a * a - 1) * b;
    }
    float peak = std::max(std::abs(x[0]), std::abs(x[1]));
    comp += (peak > comp ? attack : release) * (peak - comp);
    float gain = std::pow(std::max(1.f, comp / .045f), -.75f * squeeze);
    phase += .32f / rate;
    if (phase >= 1)
      phase -= 1;
    const float centered = .5f * (x[0] + x[1]) * gain;
    float mod = .003f * std::sin(6.2831853f * phase);
    for (int c = 0; c < 2; c++) {
      auto &buf = line[c];
      int n = int(buf.size());
      buf[cursor] = x[c] *= gain;
      float delay = rate * (.014f + (c ? mod : -mod));
      int d = int(delay), i = (cursor + n - d) % n;
      float tap = buf[i] + (delay - d) * (buf[(i + n - 1) % n] - buf[i]);
      x[c] += .45f * chorus * (tap - x[c]);
    }
    cursor = (cursor + 1) % int(line[0].size());
    float wl = x[0], wr = x[1];
    verb.processStereo(&wl, &wr, 1);
    x[0] += room * wl;
    x[1] += room * wr;
    float side = .5f * (width - 1) * (x[0] - x[1]);
    float trim = std::pow(10.f, v[15] / 20);
    auto output = [&](float y) {
      return trim *
             (clip == 0
                  ? y
                  : y + clip * (.25f * std::tanh(y * (4 + 24 * clip)) - y));
    };
    float wetL = output(x[0] + side), wetR = output(x[1] - side);
    if (bassMode || anchor.mix > 0)
      anchor.process(output(centered), wetL, wetR, bassMode, rate);
    l += blend * (wetL - l);
    r += blend * (wetR - r);
  }
};
