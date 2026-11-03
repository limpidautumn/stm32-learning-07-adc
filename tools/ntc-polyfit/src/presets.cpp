#pragma once
#include "presets.hpp"

#include "ntc.hpp"
#include "random"

namespace presets {

template <class P>
de::Config MakeConfig() {
  const auto threads =
      static_cast<de::Idx32>(std::max(1, omp_get_max_threads()));
  std::mt19937_64 rng(P::kSeed);
  std::vector<std::uint64_t> seeds(threads);
  for (auto& s : seeds) s = rng();
  constexpr auto kNp = P::kTerms * P::kNpPerD;
  return {threads, std::move(seeds), P::kTerms, kNp, P::kMaxG, P::kF, P::kCr};
}

namespace {}  // namespace

}  // namespace presets
