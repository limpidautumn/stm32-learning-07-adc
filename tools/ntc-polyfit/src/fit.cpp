#include "fit.hpp"

#include "de.hpp"
#include "ntc_coeff.hpp"
#include "presets.hpp"
#include "spdlog/spdlog.h"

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

app::ntc_coeff::CoeffsStorage Fit() {
  spdlog::info("Fitting started.");

  spdlog::info("Fitting polynomial coefficients for LnQ24...");
  const auto [ln_sol, ln_err] = Run<presets::FitLn>();
  spdlog::info("Finished. Maximum error: {:.2f}.", ln_err);

  spdlog::info("Fitting polynomial coefficients for temperature...");
  const auto [temp_sol, temp_err] = Run<presets::FitTemp>(ln_sol.data());
  spdlog::info("Finished. Maximum error: {:.2f}.", temp_err);

  spdlog::info("Performing joint refined fitting...");
  const auto [joint_sol, joint_err] =
      Run<presets::FitJoint>(ln_sol.data(), temp_sol.data());
  spdlog::info("Finished. Maximum error: {:.2f}.", joint_err);

  app::ntc_coeff::CoeffsStorage coeffs_storage;

  // Joint solution layout: [Ln coefficients | Temp coefficients].
  const auto ln_begin = joint_sol.begin();
  const auto ln_end = joint_sol.begin() + presets::FitLn::kNumTerms;
  coeffs_storage.ln.assign(ln_begin, ln_end);  // Copy Ln coefficients.
  const auto temp_begin = ln_end;
  const auto temp_end = joint_sol.end();
  coeffs_storage.temp.assign(temp_begin, temp_end);  // Copy Temp coefficients.

  spdlog::info("Fitting complete.");
  return coeffs_storage;
}

}  // namespace fit
