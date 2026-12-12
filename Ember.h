#pragma once
#include "Engine.h"
// Original performance voicing. Maintain the host controls as offsets.
inline void applyEmber(Engine &e, bool enabled) noexcept {
  e.cents = enabled ? std::array<float, 4>{-1200, -5, 6, 1200}
                    : std::array<float, 4>{};
  e.gain = enabled ? std::array<float, 4>{.65f, 1, .86f, .38f}
                   : std::array<float, 4>{1, 1, 1, 1};
  e.drift = enabled ? 2.5f : 0.f;
  e.envAmount = enabled ? 2.8f : 0.f;
  e.mod.auxOctaves = enabled ? .36f : 0.f;
  e.mod.auxHz = enabled ? .31f : .5f;
  e.mod.pwm = enabled ? .065f : 0.f;
  e.pingPong = enabled;
  e.matrix.set(1, 7, enabled ? .21f : 0.f);
  e.matrix.set(2, 5, enabled ? .24f : 0.f);
}
