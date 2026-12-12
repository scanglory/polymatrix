#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

struct Matrix {
  static constexpr std::array<std::string_view, 6> sources{
      "sine", "triangle", "filter_env", "amp_env", "wheel", "bend"};
  static constexpr std::array<std::string_view, 12> targets{
      "pitch1", "pitch2",  "pitch3", "pitch4", "width", "drive",
      "cutoff", "spacing", "res1",   "res2",   "wet",   "feedback"};
  using Values = std::array<float, targets.size()>;
  std::array<Values, sources.size()> depth{};
  bool set(unsigned src, unsigned dst, float amount) noexcept {
    if (src >= sources.size() || dst >= targets.size() ||
        !std::isfinite(amount) || std::abs(amount) > 1)
      return false;
    depth[src][dst] = amount;
    return true;
  }
  // Sources are sampled before synthesis. No destination can feed its own
  // input within the current sample. Smooth summed offsets on cable edits.
  const Values &process(const std::array<float, sources.size()> &in,
                        float alpha) noexcept {
    Values sum{};
    for (unsigned i = 0; i < sources.size(); ++i)
      for (unsigned j = 0; j < targets.size(); ++j)
        sum[j] += depth[i][j] * in[i];
    for (unsigned j = 0; j < targets.size(); ++j) {
      float goal = std::clamp(sum[j], -1.f, 1.f);
      state[j] += alpha * (goal - state[j]);
      if (std::abs(state[j] - goal) < 1.e-7f)
        state[j] = goal;
    }
    return state;
  }

private:
  Values state{};
};
