#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>

namespace isv_calc {

// Lookup table mapping ADC code to ideal sample value (m°C).
class IsvLookup {
 public:
  // Number of 12-bit ADC codes.
  static constexpr std::size_t kSize = 4096;

  // Loads the NTC temperature-resistance table from `file_path` and precomputes
  // ideal temperatures for all 4096 ADC codes.
  // Must be called once before Instance().
  static void Load(std::string_view file_path);

  // Returns the process-wide lookup. Must be called after a successful Load().
  static const IsvLookup& Instance();

  // Returns the ideal temperature in m°C for 12-bit ADC `code`.
  std::int32_t operator[](std::uint16_t code) const noexcept {
    return table_[code];
  }

 private:
  explicit IsvLookup(std::string_view file_path);
  std::array<std::int32_t, kSize> table_;
};

}  // namespace isv_calc
