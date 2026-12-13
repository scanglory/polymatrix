#pragma once
// Only the editor and host state callbacks touch the tree. The audio thread
// reads a fixed set of raw targets once per block, without locking or
// allocation.
struct TonePair {
  CriticalSection mutex;
  ValueTree stored;
  std::atomic<bool> valid{false}, editingB{false};
  std::array<std::atomic<float>, 8> core{};
  std::array<std::atomic<float>, 16> rack{};
  std::atomic<float> power{0};
  ValueTree snapshot() {
    const ScopedLock lock(mutex);
    return stored.createCopy();
  }
  void replace(ValueTree scene, State &state) {
    const ScopedLock lock(mutex);
    valid.store(false);
    stored = scene;
    editingB.store(bool(scene.getProperty("editingB", false)));
    if (!scene.isValid())
      return;
    auto raw = [&](const String &id) {
      auto *param = state.getParameter(id);
      return param->convertFrom0to1(value(scene, *param));
    };
    for (size_t i = 0; i < core.size(); ++i)
      core[i].store(raw(ids[i]));
    for (size_t i = 0; i < rack.size(); ++i)
      rack[i].store(raw(fxDials[i].id));
    power.store(raw("fxOn"));
    valid.store(true);
  }
  static float value(const ValueTree &scene, RangedAudioParameter &p) {
    float v = float(scene.getProperty(p.paramID, p.getDefaultValue()));
    return std::isfinite(v) && v >= 0 && v <= 1 ? v : p.getDefaultValue();
  }
  float fraction(float percent) const {
    if (!valid.load())
      return 0;
    return (editingB.load() ? 100.f - percent : percent) * .01f;
  }
  static float interpolate(float a, float b, float t,
                           bool logarithmic = false) {
    if (t <= 0 || a == b)
      return a;
    if (t >= 1)
      return b;
    return logarithmic && a > 0 && b > 0 ? a * std::pow(b / a, t)
                                         : a + (b - a) * t;
  }
};
