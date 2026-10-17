#!/bin/bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

ntc_hpp_path="Core/Inc/ntc.hpp"
tool_dir="tools/ntc-polyfit"
build_dir="${tool_dir}/build"
exec_file_path="${build_dir}/ntc-polyfit"

cp "${ntc_hpp_path}" "${tool_dir}/include/ntc.hpp"

cmake -S "${tool_dir}" -B "${build_dir}"
cmake --build "${build_dir}"

"${exec_file_path}"
