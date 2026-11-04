#pragma once

#include <cstdint>

#include "de.hpp"

namespace presets {

// DE tuning shared by all presets; a preset may shadow any member.
struct Preset {
  static constexpr std::uint32_t kNpPerD = 6u;     // NP = D * kNpPerD
  static constexpr std::uint32_t kMaxG = 10'000u;  // Generations
  static constexpr double kF = 0.8;                // Differential weight
  static constexpr double kCr = 0.9;               // Crossover rate
  static constexpr std::uint64_t kSeed = 42;       // Root seed
};

class FitLn : public Preset {
 public:
  // Number of coefficients in the target Ln polynomial.
  static constexpr std::uint32_t kNumTerms = 7;

  // The evaluation function used to calculate the maximum error.
  double operator()(const de::Gene* ln_coeffs) const;

  // Initial ranges for each dimension of the population.
  std::vector<std::array<de::Gene, 2>> InitRange() const;
};

class FitTemp : public Preset {
 public:
  // Number of coefficients in the target Temp polynomial.
  static constexpr std::uint32_t kNumTerms = 6;

  // Pass in the previously fitted Ln coefficients to construct.
  explicit FitTemp(const de::Gene* ln_coeffs);

  // The evaluation function used to calculate the maximum error.
  double operator()(const de::Gene* temp_coeffs) const;

  // Initial ranges for each dimension of the population.
  std::vector<std::array<de::Gene, 2>> InitRange() const;

 private:
  const de::Gene* const ln_coeffs_;
};

class FitJoint : public Preset {
 private:
  static constexpr std::uint32_t kLnTerms = FitLn::kNumTerms;
  static constexpr std::uint32_t kTempTerms = FitTemp::kNumTerms;

 public:
  static constexpr std::uint32_t kNumTerms = kLnTerms + kTempTerms;

  // Pass in the previously fitted Ln and Temp coefficients to construct.
  explicit FitJoint(const de::Gene* ln_coeffs, const de::Gene* temp_coeffs);

  // The evaluation function used to calculate the maximum error.
  double operator()(const de::Gene* coeffs) const;

  // Initial ranges for each dimension of the population.
  std::vector<std::array<de::Gene, 2>> InitRange() const;

 private:
  // The initial population radius for Ln during joint fine-tuning.
  struct LnRadius {
    static constexpr double kRel = 0x1p-6;     // Relative radius
    static constexpr de::Gene kMin = 0;        // Minimum radius
    static constexpr de::Gene kMax = 1 << 24;  // Maximum radius
  };

  // The initial population radius for Temp during joint fine-tuning.
  struct TempRadius {
    static constexpr double kRel = 0x1p-6;     // Relative radius
    static constexpr de::Gene kMin = 0;        // Minimum radius
    static constexpr de::Gene kMax = 1 << 24;  // Maximum radius
  };

  const de::Gene* const ln_coeffs_;
  const de::Gene* const temp_coeffs_;
};

// Builds the DE configuration from a preset.
template <class P>
de::Config MakeConfig(const P& preset);

}  // namespace presets
