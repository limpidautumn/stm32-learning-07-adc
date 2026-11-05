#!/bin/bash
# Build and run ntc-polyfit; prefer clang++ if available.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

build_type="${1:-Release}"

# Paths
tool_dir="tools/ntc-polyfit"
build_dir="${tool_dir}/build"
exec_file_path="${build_dir}/ntc-polyfit"
ntc_hpp_path="Core/Inc/ntc.hpp"
ntc_tr_table_path="data/ntc-tr-table.csv"
ntc_coeff_hpp_path="Core/Inc/ntc_coeff.hpp"

# Sync header into tool include dir
cp "${ntc_hpp_path}" "${tool_dir}/include/ntc.hpp"

# Prefer clang++; otherwise use CMake defaults
cc_args=()
if command -v clang++ >/dev/null; then
  cc_args=(-DCMAKE_CXX_COMPILER=clang++)
fi

# Configure and build
cmake -S "${tool_dir}" -B "${build_dir}" -DCMAKE_BUILD_TYPE="${build_type}" "${cc_args[@]}"
cmake --build "${build_dir}" --parallel

# Run
"${exec_file_path}" "--tr-table=${ntc_tr_table_path}" "--out-header=${ntc_coeff_hpp_path}"
