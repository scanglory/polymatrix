#include "Engine.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace std;
using Samples = vector<float>;
void save(string id, int rate, Samples &x) {
  double energy = 0;
  float peak = 0;
  for (float v : x) {
    if (!isfinite(v) || abs(v) > 16)
      throw runtime_error(id);
    energy += v * v;
    peak = max(peak, abs(v));
  }
  if (peak < 1e-6)
    throw runtime_error("silent " + id);
  double gain = min(0.08 / sqrt(energy / x.size()), 0.94 / peak);
  ofstream out("evidence/" + id + ".wav", ios::binary);
  out.exceptions(ios::badbit | ios::failbit);
  auto put = [&](uint32_t n, int size = 4) {
    out.write(reinterpret_cast<char *>(&n), size);
  };
  out << "RIFF";
  put(36 + 2 * x.size());
  out << "WAVEfmt ";
  put(16);
  put(1, 2);
  put(2, 2);
  put(rate);
  put(rate * 4);
  put(4, 2);
  put(16, 2);
  out << "data";
  put(2 * x.size());
  for (float v : x)
    put(int(lround(v * gain * 32767)), 2);
}
int render() {
  filesystem::create_directories("evidence");
  ofstream log("evidence/bench.csv");
  log << "id,rate,model,os,ns_per_sample,peak,tail\n";
  for (int rate : {44100, 48000, 96000}) {
    string prefix = to_string(rate) + "_";
    for (int model : {0, 1, 2})
      for (int os : {1, 2, 4}) {
        string id = prefix + to_string(model) + "_" + to_string(os);
        Samples x(rate * 2), fc(rate * 2), r(rate * 2), y(rate * 2);
        for (int i = 0; i < rate * 2; i++) {
          double t = double(i % rate) / rate;
          x[i] = (i < rate ? .25 : 6) * sin(2 * numbers::pi * 173 * i / rate);
          fc[i] = 60 * pow(300, t);
          r[i] = min(1., 1.4 * t);
        }
        Filter f;
        auto start = chrono::steady_clock::now();
        for (int i = 0; i < rate * 2; i++)
          y[i] = f.tick(x[i], fc[i], r[i], rate, model, os);
        double ns =
            chrono::duration<double, nano>(chrono::steady_clock::now() - start)
                .count() /
            y.size();
        float peak = 0, tail = 0;
        Samples stereo;
        for (float v : y) {
          peak = max(peak, abs(v));
          stereo.insert(stereo.end(), {v, v});
        }
        save(id, rate, stereo);
        for (int i = 0; i < rate; i++) {
          auto v = f.tick(0, 18000, 1, rate, model, os);
          if (!isfinite(v))
            return 2;
          if (i > rate * 0.9)
            tail = max(tail, abs(v));
        }
        log << id << ',' << rate << ',' << model << ',' << os << ',' << ns
            << ',' << peak << ',' << tail << '\n';
        if (tail > 0.001)
          return 3;
        ofstream raw("evidence/" + id + ".f32", ios::binary);
        for (int test : {0, 1}) {
          Filter probe;
          for (int i = -rate / 4; i < rate; i++) {
            float v = probe.tick(
                test ? float(i == 0) * .001f
                     : 4 * sin(2 * numbers::pi * 7013 * i / rate),
                test ? 2000 : 15000, test ? .5 : .2, rate, model, os);
            if (i >= 0)
              raw.write(reinterpret_cast<char *>(&v), 4);
          }
        }
      }
    for (string name : {"saw", "square", "triangle", "sine", "pulse", "beat",
                        "drive", "envelope", "chord", "delay", "series",
                        "parallel", "stereo", "noise"}) {
      Engine e(rate);
      e.candidate = 1;
      e.factor = 4;
      e.count = (name == "saw" || name == "square" || name == "triangle" ||
                 name == "pulse" || name == "sine" || name == "envelope")
                    ? 1
                    : 4;
      e.wave = name == "pulse"      ? 4
               : name == "square"   ? 1
               : name == "triangle" ? 2
               : name == "sine"     ? 3
                                    : 0;
      if (e.count == 1)
        e.cutoff = 16000;
      if (name == "noise") {
        e.noise = .5;
        e.drift = 3;
      }
      if (name == "drive")
        e.drive = 7;
      if (name == "delay")
        e.delay = .55;
      if (name == "envelope") {
        e.cutoff = 400;
        e.envAmount = 4;
        e.amp.curved = e.contour.curved = true;
      }
      if (name == "series")
        e.route = 0;
      if (name == "parallel")
        e.route = 1;
      Samples data;
      e.on(57);
      for (int i = 0; i < rate * 2; i++) {
        if (name == "chord")
          for (int j = 1; j <= 3; j++) {
            if (i == rate * j / 5)
              e.on(57 + 3 * j);
            if (i == rate + rate * j / 10)
              e.off(57 + 3 * j);
          }
        if (i == rate)
          e.off(57);
        auto s = e.tick();
        data.insert(data.end(), s.begin(), s.end());
      }
      save(prefix + name, rate, data);
    }
  }
  cout << "Render complete\n";
  return 0;
}
