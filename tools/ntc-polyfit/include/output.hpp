#pragma once

#include <string>

#include "ntc_coeff.hpp"

namespace output {

void CreateNtcCoeffHeaderFile(const std::string& file_path,
                              app::ntc_coeff::CoeffsStorage coeffs);

}
