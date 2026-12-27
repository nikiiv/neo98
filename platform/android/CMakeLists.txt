cmake_minimum_required(VERSION 3.22)
project(Neo98Android LANGUAGES CXX ASM)

# Keep symbols and assertions in debug. Frame conversion and the shared
# scheduler must still fit inside the emulated display's retrace interval.
add_compile_options("$<$<AND:$<CONFIG:Debug>,$<COMPILE_LANGUAGE:CXX>>:-O2>")

add_library(neo98 SHARED activity.cpp)
target_compile_features(neo98 PRIVATE cxx_std_20)
target_compile_options(neo98 PRIVATE -Wall -Wextra -Werror)
target_link_libraries(neo98 PRIVATE android log)

set(root "${CMAKE_CURRENT_LIST_DIR}/../..")
add_library(fex OBJECT
    ${root}/tools/host_fex_cpu.cpp
    cpu_probe.cpp)
target_compile_features(fex PRIVATE cxx_std_20)
target_compile_definitions(fex PRIVATE ARCHITECTURE_arm64=1 FEX_DISABLE_TELEMETRY=1 NEO98_NO_UNICORN)
include("${root}/build/android/fex/core.cmake")
add_library(runtime OBJECT guest.cpp)
target_compile_features(runtime PRIVATE cxx_std_20)
target_include_directories(runtime PRIVATE "${root}/build/android/generated")
include("${root}/build/android/runtime.cmake")
target_link_libraries(neo98 PRIVATE fex runtime)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(glslang glslangValidator REQUIRED NO_CMAKE_FIND_ROOT_PATH)
set(shaders "${root}/build/android/generated/vulkan_shaders.h")
file(GLOB inputs CONFIGURE_DEPENDS "${root}/tools/shaders/*")
add_custom_command(OUTPUT "${shaders}"
    COMMAND "${Python3_EXECUTABLE}" "${root}/tools/build_vulkan_shaders.py"
            --compiler "${glslang}" --output "${shaders}"
    DEPENDS "${root}/tools/build_vulkan_shaders.py" ${inputs}
    VERBATIM)
set(shaderc "${root}/build/android/shaderc")
add_library(renderer OBJECT
    render_probe.cpp
    ${root}/tools/host_vulkan.cpp
    ${root}/tools/vulkan_program.cpp
    ${root}/src/d3d_shader_msl.cpp
    "${shaders}")
target_compile_features(renderer PRIVATE cxx_std_20)
target_compile_definitions(renderer PRIVATE NEO98_VULKAN_SHADERS_HEADER="${shaders}")
target_include_directories(renderer PRIVATE "${shaderc}/include")
target_link_libraries(renderer PUBLIC "${shaderc}/libs/c++_static/arm64-v8a/libshaderc.a" vulkan)
target_link_libraries(neo98 PRIVATE renderer)
