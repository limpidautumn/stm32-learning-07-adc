#include "isv_calc.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <vector>

namespace isv_calc {

namespace {

// Lookup table mapping ADC code to ideal sample value (m°C).
class IsvLookup {
 public:
  // Number of 12-bit ADC codes.
  static constexpr std::size_t kSize = 4096;

  // Loads an NTC temperature-resistance table and precomputes the lookup.
  explicit IsvLookup(const std::filesystem::path& file_path);

  // Returns ideal temperature in m°C for `code`.
  std::int32_t operator[](std::uint16_t code) const noexcept {
    return isv_table_[code];
  }

 private:
  std::array<std::int32_t, kSize> isv_table_;
};

constexpr double kPullUp = 1e4;  // 10kΩ pull-up

struct Row {
  double t;     // temperature in °C
  double ln_r;  // ln(resistance) in ln(Ω)
};
bool operator<(const Row& a, const Row& b) { return a.ln_r < b.ln_r; }

double Interpolate(const std::vector<Row>& table, double ln_r) {
  Row ip{0, ln_r};  // The row requiring interpolation
  const auto it = std::lower_bound(table.begin(), table.end(), ip);
  if (it == table.begin()) return table.front().t;
  if (it == table.end()) return table.back().t;
  const Row& hi = *it;  // The first row greater than or equal to `ip`
  const Row& lo = *std::prev(it);  // The first row less than `ip`
  const double alpha = (ip.ln_r - lo.ln_r) / (hi.ln_r - lo.ln_r);  // in (0,1]
  ip.t = lo.t + alpha * (hi.t - lo.t);
  return ip.t;
}

std::optional<IsvLookup> g_isv;

}  // namespace

IsvLookup::IsvLookup(const std::filesystem::path& file_path) {
  // Read the temperature-resistance table for the NTC thermistor from a file.
  auto table = [&]() {
    std::vector<Row> tbl;

    std::ifstream ifs(file_path);
    if (!ifs) throw std::runtime_error("cannot open: " + file_path.string());

    std::string hdr;
    if (!std::getline(ifs, hdr)) throw std::runtime_error("missing header");

    double t, r;
    char c;
    while (ifs >> t >> c >> r) tbl.push_back({t, std::log(r)});
    if (!ifs.eof()) throw std::runtime_error("malformed table");
    if (tbl.empty()) throw std::runtime_error("empty table");
    return tbl;
  }();

  // Sort to enable binary search.
  std::sort(table.begin(), table.end());

  for (std::uint16_t code = 0; code < kSize; ++code) {
    const double d = std::clamp<double>(code, 1, kSize - 1);
    // a = d / 4096, a in (0,1), a = R / (R + 10k).
    const double ln_r = std::log(kPullUp * d / (kSize - d));
    isv_table_[code] = Interpolate(table, ln_r) * 1e3;
  }
}

void LoadIsvLookup(const std::filesystem::path& file_path) {
  static std::once_flag flag;
  std::call_once(flag, [&]() { g_isv.emplace(file_path); });
}

std::int32_t IdealSampleValues(std::uint16_t code) noexcept {
  assert(g_isv.has_value());
  return (*g_isv)[code];
}

}  // namespace isv_calc
