cmake_minimum_required(VERSION 3.22)
project(ntc-polyfit VERSION 0.1.0 LANGUAGES CXX)

# For clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(${PROJECT_NAME} src/main.cpp)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_17)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic -Werror -O2)
target_include_directories(${PROJECT_NAME} PRIVATE include)

include(FetchContent)

# etl
FetchContent_Declare(etl
  GIT_REPOSITORY https://github.com/ETLCPP/etl.git
  GIT_TAG 20.49.0
)
FetchContent_MakeAvailable(etl)
target_link_libraries(${PROJECT_NAME} PRIVATE etl::etl)
