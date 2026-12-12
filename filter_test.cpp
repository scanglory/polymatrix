#include "Engine.h"
#include <iostream>
#include <stdexcept>

void require(bool ok) {
  if (!ok)
    throw std::runtime_error("filter regression");
}

double response(int rate, int os, int model, int hz, bool hp) {
  Filter f;
  double power = 0;
  for (int i = -rate / 10; i < rate / 10; ++i) {
    float x = 0.001 * std::sin(2 * std::numbers::pi * hz * i / rate);
    float y = f.tick(x, 2000, 0, rate, model, os, hp);
    if (i >= 0)
      power += double(y) * y;
  }
  return 10 * std::log10(power * 20e6 / rate);
}
int main() {
  std::cout << "rate,os,model,hp_500_db,hp_2000_db,hp_8000_db,lp_2000_db,"
               "stress_peak,late_tail\n";
  for (int rate : {44100, 48000, 96000})
    for (int os : {1, 2, 4})
      for (int model : {0, 1, 2}) {
        double low = response(rate, os, model, 500, true);
        double mid = response(rate, os, model, 2000, true);
        double high = response(rate, os, model, 8000, true);
        double lp = response(rate, os, model, 2000, false);
        require(low < -47 && high > -1.5 && high < 0.1 &&
                std::abs(mid + 12.0412) < 0.1 && std::abs(mid - lp) < .01);
        Filter hp;
        float peak = 0, tail = 0;
        for (int i = 0; i < rate * 2; ++i) {
          float hz = i < rate ? 20 * std::pow(900., double(i) / rate) : 2000;
          float x = i < rate
                        ? 8 * std::sin(2 * std::numbers::pi * 1501 * i / rate)
                        : 0;
          float y = hp.tick(x, hz, 1, rate, model, os, true);
          require(std::isfinite(y));
          peak = std::max(peak, std::abs(y));
          if (i > rate * 1.9)
            tail = std::max(tail, std::abs(y));
        }
        std::cout << rate << ',' << os << ',' << model << ',' << low << ','
                  << mid << ',' << high << ',' << lp << ',' << peak << ','
                  << tail << std::endl;
        require(peak < 16 && tail < .001);
      }
}
