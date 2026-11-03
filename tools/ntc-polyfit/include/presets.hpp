#pragma once

#include <cstdint>

#include "de.hpp"
#include "ntc_coeff.hpp"

namespace presets {

// DE tuning shared by all presets; a preset may shadow any member.
struct Preset {
  static constexpr std::uint32_t kNpPerD = 6u;     // NP = D * kNpPerD
  static constexpr std::uint32_t kMaxG = 10'000u;  // Generations
  static constexpr double kF = 0.8;                // Differential weight
  static constexpr double kCr = 0.9;               // Crossover rate
  static constexpr std::uint64_t kSeed = 42;       // Root seed
};

// Builds the DE configuration from a preset.
template <class P>
de::Config MakeConfig();

}  // namespace presets
