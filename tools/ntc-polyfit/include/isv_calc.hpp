#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>

namespace isv_calc {

// Loads the NTC temperature-resistance table from `file_path` and precomputes
// ideal temperatures for all 4096 ADC codes.
void LoadIsvLookup(const std::filesystem::path& file_path);

// Returns the ideal temperature in m°C for 12-bit ADC `code`.
// Must be called after a successful LoadIsvLookup().
std::int32_t IdealSampleValues(std::uint16_t code) noexcept;

}  // namespace isv_calc
