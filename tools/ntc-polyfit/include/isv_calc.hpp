#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>

namespace isv_calc {

class IdealSampleValue {
 public:
  static constexpr std::size_t kSize = 4096;

  explicit IdealSampleValue(const std::filesystem::path& file_path);

  std::int32_t operator[](std::uint16_t code) const noexcept {
    return isv_table_[code];
  }

 private:
  std::array<std::int32_t, kSize> isv_table_;
};

}  // namespace isv_calc
