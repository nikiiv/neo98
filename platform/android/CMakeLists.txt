cmake_minimum_required(VERSION 3.22)
project(Neo98Android LANGUAGES CXX)

add_library(neo98 SHARED activity.cpp)
target_compile_features(neo98 PRIVATE cxx_std_20)
target_compile_options(neo98 PRIVATE -Wall -Wextra -Werror)
target_link_libraries(neo98 PRIVATE android log)

set(root "${CMAKE_CURRENT_LIST_DIR}/../..")
add_library(fex OBJECT
    ${root}/tools/host_fex_cpu.cpp
    ${root}/src/x86_cpu.cpp
    ${root}/src/x86_address_space.cpp
    cpu_probe.cpp)
target_compile_features(fex PRIVATE cxx_std_20)
target_compile_definitions(fex PRIVATE ARCHITECTURE_arm64=1 FEX_DISABLE_TELEMETRY=1 NEO98_NO_UNICORN)
include("${root}/build/android/fex/core.cmake")
target_link_libraries(neo98 PRIVATE fex)
