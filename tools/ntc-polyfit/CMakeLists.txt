cmake_minimum_required(VERSION 3.23)
project(ntc-polyfit VERSION 0.1.0 LANGUAGES CXX)

# Only GCC and Clang are supported.
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  message(
    FATAL_ERROR
    "Unsupported compiler: ${CMAKE_CXX_COMPILER_ID}. Use GCC or Clang."
  )
endif()

# Warn when GCC is used; Clang is preferred.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  message(WARNING "GCC detected. Clang is recommended.")
endif()

# Disable compiler-specific extensions.
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile command for clangd and other tools.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default to Debug.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# libstdc++ debug mode: validates iterators and container preconditions.
add_compile_definitions("$<$<CONFIG:Debug>:_GLIBCXX_DEBUG>")

# Threads for std::thread.
find_package(Threads REQUIRED)

# OpenMP for omp pragmas.
find_package(OpenMP REQUIRED)

include(FetchContent)

# Fetch ETL.
FetchContent_Declare(
  etl
  GIT_REPOSITORY https://github.com/ETLCPP/etl.git
  GIT_TAG 20.49.0
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(etl)

# Fetch spdlog.
FetchContent_Declare(
  spdlog
  GIT_REPOSITORY https://github.com/gabime/spdlog.git
  GIT_TAG v1.17.0
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(spdlog)

# Fetch fmt.
FetchContent_Declare(
  fmt
  GIT_REPOSITORY git@github.com:fmtlib/fmt.git
  GIT_TAG 12.2.0
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(fmt)

# Executable targets, source files, and include directories.
add_executable(${PROJECT_NAME})
target_sources(
  ${PROJECT_NAME}
  PRIVATE
    src/main.cpp
    src/args.cpp
    src/fit.cpp
    src/isv_calc.cpp
    src/output.cpp
    src/presets.cpp
)
target_include_directories(${PROJECT_NAME} PRIVATE include)

# Require C++17.
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_17)

# Compile definitions.
target_compile_definitions(
  ${PROJECT_NAME}
  PRIVATE
    # Tag this build as the NTC polynomial-fit target.
    NTC_POLYFIT
    # ETL runtime checks + verbose diagnostics.
    "$<$<CONFIG:Debug>:ETL_THROW_EXCEPTIONS;ETL_VERBOSE_ERRORS;ETL_CHECK_PUSH_POP;ETL_CHECK_INDEX_OPERATOR;ETL_CHECK_EXTRA;ETL_DEBUG>"
)

# Compile options.
target_compile_options(
  ${PROJECT_NAME}
  PRIVATE
    # General: Enable overflow wrap-around.
    -fwrapv
    # General: Enable warnings.
    "-Wall;-Wextra;-pedantic-errors"
    # Debug: strict warnings + ASan/UBSan.
    "$<$<CONFIG:Debug>:-Og;-Werror;-fno-omit-frame-pointer;-fsanitize=address,undefined;-fno-sanitize-recover=all>"
    # Release: enable host SIMD (non-portable).
    "$<$<CONFIG:Release>:-O3;-march=native>"
    # Release, GCC: Report unvectorized loops.
    "$<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:GNU>>:-fopt-info-vec-missed>"
    # Release, Clang: Report unvectorized loops.
    "$<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:Clang>>:-Rpass-missed=loop-vectorize;-Rpass-analysis=loop-vectorize>"
    # Debug: keep -Wpass-failed a warning despite -Werror.
    "$<$<CONFIG:Debug>:-Wno-error=pass-failed>"
)

# Link options.
target_link_options(
  ${PROJECT_NAME}
  PRIVATE
    # Debug: ASan/UBSan runtime.
    "$<$<CONFIG:Debug>:-fsanitize=address,undefined>"
)

# Link dependencies.
target_link_libraries(
  ${PROJECT_NAME}
  PRIVATE etl::etl Threads::Threads OpenMP::OpenMP_CXX spdlog::spdlog fmt::fmt
)
