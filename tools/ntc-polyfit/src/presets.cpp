#include "presets.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <iterator>
#include <limits>
#include <random>
#include <utility>

#include "de.hpp"
#include "isv_calc.hpp"
#include "ntc.hpp"
#include "ntc_coeff.hpp"

namespace presets {

namespace {

// Reference Ln values in Q56.
const auto kLnRefQ56 = []() {
  std::array<std::int64_t, 4096> t{};
  for (std::uint32_t x = 1; x <= 4095; ++x)
    t[x] = std::llround(0x1p+56 * std::log(static_cast<double>(x)));
  return t;
}();

// Q24 -> Q56 conversion scale.
constexpr std::int64_t kQ24ToQ56Scale = std::int64_t{1} << 32;

// Q56 -> Q24 conversion scale.
constexpr double kQ56ToQ24Scale = 0x1p-32;

constexpr de::Gene kMinGene = std::numeric_limits<de::Gene>::min();
constexpr de::Gene kMaxGene = std::numeric_limits<de::Gene>::max();

std::vector<std::array<de::Gene, 2>> FullRange(std::uint32_t d) {
  return std::vector<std::array<de::Gene, 2>>(d, {kMinGene, kMaxGene});
}

template <typename Spec>
std::vector<std::array<de::Gene, 2>> RadiusRange(std::size_t d,
                                                 const de::Gene* centers) {
  static_assert(Spec::kRel >= 0);
  static_assert(Spec::kMin >= 0 && Spec::kMin <= Spec::kMax);

  std::vector<std::array<de::Gene, 2>> range(d);

  for (std::size_t i = 0; i < d; ++i) {
    const auto& c = centers[i];
    auto& [lo, hi] = range[i];
    de::Gene r = static_cast<de::Gene>(std::ceil(std::abs(Spec::kRel * c)));
    r = std::clamp(r, Spec::kMin, Spec::kMax);
    lo = c < kMinGene + r ? kMinGene : c - r;
    hi = c > kMaxGene - r ? kMaxGene : c + r;
  }

  return range;
}

template <typename T>
void append(std::vector<T>& a, std::vector<T>&& b) {
  a.insert(a.end(), std::make_move_iterator(b.begin()),
           std::make_move_iterator(b.end()));
}

}  // namespace

std::vector<std::array<de::Gene, 2>> FitLn::InitRange() const {
  return FullRange(kNumTerms);
}

double FitLn::operator()(const de::Gene* ln_coeffs) const {
  app::ntc_coeff::Coeffs c{ln_coeffs, nullptr};
  std::int64_t worst = 0;
#pragma omp simd reduction(max : worst)
  for (std::uint32_t x = 1; x <= 4095; ++x) {
    // const double fitted_val = static_cast<double>(app::Ntc::LnQ24(c, x));
    // const double err = std::abs(fitted_val - kLnTable[x]);
    const auto d = app::Ntc::LnQ24(c, x) * kQ24ToQ56Scale - kLnRefQ56[x];
    worst = std::max(worst, std::abs(d));
  }
  return worst * kQ56ToQ24Scale;
}

FitTemp::FitTemp(const de::Gene* ln_coeffs) : ln_coeffs_(ln_coeffs) {}

std::vector<std::array<de::Gene, 2>> FitTemp::InitRange() const {
  return FullRange(kNumTerms);
}

double FitTemp::operator()(const de::Gene* temp_coeffs) const {
  app::ntc_coeff::Coeffs c{ln_coeffs_, temp_coeffs};
  const auto& isv = isv_calc::IsvLookup::Instance();
  std::int32_t worst = 0;
#pragma omp simd reduction(max : worst)
  for (std::uint32_t x = 0; x < 4096; ++x) {
    const auto d = app::Ntc::Millidegrees(c, x) - isv[x];
    worst = std::max(worst, std::abs(d));
  }
  return worst;
}

FitJoint::FitJoint(const de::Gene* ln_coeffs, const de::Gene* temp_coeffs)
    : ln_coeffs_(ln_coeffs), temp_coeffs_(temp_coeffs) {}

std::vector<std::array<de::Gene, 2>> FitJoint::InitRange() const {
  auto ln_r = RadiusRange<LnRadius>(kLnTerms, ln_coeffs_);
  auto temp_r = RadiusRange<TempRadius>(kTempTerms, temp_coeffs_);
  append(ln_r, std::move(temp_r));
  return ln_r;
}

double FitJoint::operator()(const de::Gene* coeffs) const {
  // [0, kLnTerms) -> ln_coeffs
  const de::Gene* const ln_coeffs = coeffs;
  // [kLnTerms, kLnTerms + kTempTerms) -> temp_coeffs
  const de::Gene* const temp_coeffs = coeffs + kLnTerms;

  app::ntc_coeff::Coeffs c{ln_coeffs, temp_coeffs};
  const auto& isv = isv_calc::IsvLookup::Instance();
  std::int32_t worst = 0.0;
#pragma omp simd reduction(max : worst)
  for (std::uint32_t x = 0; x < 4096; ++x) {
    const auto d = app::Ntc::Millidegrees(c, x) - isv[x];
    worst = std::max(worst, std::abs(d));
  }
  return worst;
}

template <class P>
de::Config MakeConfig(const P& preset) {
  const auto threads = std::max<de::Idx32>(1, omp_get_max_threads());
  std::mt19937_64 rng(P::kSeed);
  std::vector<std::uint64_t> seeds(threads);
  for (auto& s : seeds) s = rng();
  return {threads,      std::move(seeds),
          P::kNumTerms, P::kNumTerms * P::kNpPerD,
          P::kMaxG,     P::kF,
          P::kCr,       preset.InitRange()};
}

template de::Config MakeConfig<FitLn>(const FitLn&);
template de::Config MakeConfig<FitTemp>(const FitTemp&);
template de::Config MakeConfig<FitJoint>(const FitJoint&);

}  // namespace presets
