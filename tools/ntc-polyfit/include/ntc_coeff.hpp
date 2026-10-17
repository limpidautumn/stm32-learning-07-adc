#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

// -----------------------------------------------------------------------------
// This header file provides the definitions for poly_ln::kC and poly_temp::kC,
// serving as an interface between the curve-fitting algorithms and ntc.hpp.
// Its implementation differs from that of Core/Inc/ntc_coeff.hpp; the latter
// acts as an output of the program and stores the coefficients.
// -----------------------------------------------------------------------------

namespace app::ntc_coeff {

namespace poly_ln {
extern std::vector<std::int32_t> kC;  // Guaranteed to have a fixed length
extern std::size_t kNumTerms;  // Guaranteed to remain consistent with kC.size()
}  // namespace poly_ln

namespace poly_temp {
extern std::vector<std::int32_t> kC;  // Same as above
extern std::size_t kNumTerms;         // Same as above
}  // namespace poly_temp

}  // namespace app::ntc_coeff
