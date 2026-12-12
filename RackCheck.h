void checkRack() {
  for (int sr : {44100, 48000, 96000}) {
    Rack rack(sr);
    auto params = rack.v;
    float prev = 0;
    int crossings = 0;
    for (int n = 0; n < sr * 3; n++) {
      float x = .13f * std::sin(2 * 3.14159265 * 100 * n / sr);
      float l = x, r = x;
      if (n == sr)
        params[4] = 1;
      if (n >= 2 * sr && n % 511 == 0) {
        for (int i = 0; i < 16; i++)
          params[i] = ((n + i) % 2) ? fxDials[i].lo : fxDials[i].hi;
      }
      rack.process(l, r, params, n < sr * 2 || n % 4096 < 3000);
      if (!std::isfinite(l + r) || std::max(std::abs(l), std::abs(r)) > 4)
        throw std::runtime_error("rack automation instability");
      if (n < sr && (l != x || r != x))
        throw std::runtime_error("neutral rack colour");
      if (n >= sr * 1.5 && n < 2 * sr && prev < 0 && l - x >= 0)
        crossings++;
      prev = l - x;
    }
    if (std::abs(crossings - 25) > 1)
      throw std::runtime_error("octave divide");
  }
}
