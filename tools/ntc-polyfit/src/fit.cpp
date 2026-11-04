#include "fit.hpp"

#include <iostream>

#include "de.hpp"
#include "ntc_coeff.hpp"
#include "presets.hpp"

namespace fit {

namespace {

template <class Preset, class... Args>
auto Run(Args&&... args) {
  Preset cost{std::forward<Args>(args)...};
  de::DifferentialEvolution<Preset> solver(presets::MakeConfig(cost),
                                           std::move(cost));
  return solver.Run();
}

}  // namespace

}  // namespace fit
