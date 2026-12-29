cmake_minimum_required(VERSION 3.22)
project(Neo98Android LANGUAGES CXX ASM)

# Keep symbols and assertions in debug. Frame conversion and the shared
# scheduler must still fit inside the emulated display's retrace interval.
add_compile_options("$<$<AND:$<CONFIG:Debug>,$<COMPILE_LANGUAGE:CXX>>:-O2>")

add_library(neo98 SHARED activity.cpp)
target_compile_features(neo98 PRIVATE cxx_std_20)
target_compile_options(neo98 PRIVATE -Wall -Wextra -Werror)
target_link_libraries(neo98 PRIVATE android log aaudio)

set(root "${CMAKE_CURRENT_LIST_DIR}/../..")
add_library(fex OBJECT
    ${root}/tools/host_fex_cpu.cpp
    cpu_probe.cpp)
target_compile_features(fex PRIVATE cxx_std_20)
target_compile_definitions(fex PRIVATE ARCHITECTURE_arm64=1 FEX_DISABLE_TELEMETRY=1)
include("${root}/build/android/fex/core.cmake")
add_library(runtime OBJECT guest.cpp)
target_compile_features(runtime PRIVATE cxx_std_20)
target_include_directories(runtime PRIVATE "${root}/build/android/generated")
include("${root}/build/android/runtime.cmake")
# The shared dual-CPU adapter selects this engine only for segmented
# code and far returns to it. PE execution stays on the FEX backend.
set(win16 "${root}/build/android/unicorn/arm64-v8a")
target_link_libraries(neo98 PRIVATE fex runtime
    "${win16}/libunicorn-static.a" "${win16}/libx86_64-softmmu.a" "${win16}/libunicorn-common.a")

# Android maps the libretro core straight from the signed APK. Resolve
# its C entry points at run time, with an independent image per DOS box.
set(dos "${root}/build/android/dosbox")
set(core "${dos}/source")
add_library(dosbox SHARED)
include("${dos}/core.cmake")
target_include_directories(dosbox PRIVATE "${core}/include" "${core}")
target_compile_definitions(dosbox PRIVATE NDEBUG __LIBRETRO__ DISABLE_DYNAREC _FILE_OFFSET_BITS=64)
target_compile_options(dosbox PRIVATE -O2 -Wno-address-of-packed-member -Wno-format -Wno-switch)
set_target_properties(dosbox PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED YES OUTPUT_NAME dosbox-pure)
target_link_options(dosbox PRIVATE "-Wl,--version-script=${dos}/exports.map" -Wl,-Bsymbolic)
target_link_libraries(dosbox PRIVATE log)
add_dependencies(neo98 dosbox)
target_sources(runtime PRIVATE "${root}/tools/host_dos_vm.cpp")
target_compile_definitions(runtime PRIVATE NEO98_WITH_DOSBOX)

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

option(NEO98_PROFILE "Build a symbolized Android runtime for sampling" OFF)
if(NEO98_PROFILE)
    foreach(part neo98 runtime fex renderer)
        target_compile_definitions(${part} PRIVATE NDEBUG)
        target_compile_options(${part} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-fno-omit-frame-pointer;-mno-omit-leaf-frame-pointer>")
    endforeach()
endif()

option(NEO98_TIMINGS "Collect per-stage Android timing counters" OFF)
if((NEO98_PROFILE OR NEO98_STATE_OPT) AND NEO98_TIMINGS)
    foreach(part runtime fex renderer)
        target_compile_definitions(${part} PRIVATE NEO98_TIMINGS)
    endforeach()
endif()

if(NEO98_TEXTURE_TRACE)
    if(NOT NEO98_TIMINGS)
        message(FATAL_ERROR "Use -PtextureTrace with -Ptimings")
    endif()
    target_compile_definitions(renderer PRIVATE NEO98_TEXTURE_TRACE)
endif()

# One replacement object precedes the static archive in diagnostic builds.
# Leave the pinned FEX tree and all ordinary builds untouched.
if((NEO98_PROFILE OR NEO98_STATE_OPT) AND NEO98_TIMINGS AND NEO98_DX_PROBE)
    if(NOT NEO98_DX_PROBE MATCHES "^(pc|com)$")
        message(FATAL_ERROR "Select dxProbe=pc or dxProbe=com")
    endif()
    set(probe "${CMAKE_CURRENT_BINARY_DIR}/dx_${NEO98_DX_PROBE}.o")
    add_custom_command(OUTPUT "${probe}"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/dx_probe.py"
                "${CMAKE_MAKE_PROGRAM}" "${probe}" "${NEO98_DX_PROBE}"
        DEPENDS dx_probe.py "${root}/build/android/fex/arm64-v8a/FEXCore/Source/libFEXCore.a"
        VERBATIM)
    target_sources(neo98 PRIVATE "${probe}")
    target_sources(runtime PRIVATE dx_probe.cpp)
    target_compile_definitions(fex PRIVATE NEO98_DX_PROBE)
    if(NEO98_STATE_OPT)
        # Restored processes can share guest addresses. Sample host PCs only,
        # without the PE and DirectX hooks in the serialized runtime.
        set_property(SOURCE guest.cpp APPEND PROPERTY COMPILE_DEFINITIONS NEO98_DX_PROBE)
    else()
        target_compile_definitions(runtime PRIVATE NEO98_DX_PROBE)
    endif()
endif()
# Explicit developer build only. Preserve writable globals for the
# desktop machine serializer without changing ordinary APKs.
if(NEO98_STATE_OPT)
    set_property(TARGET runtime PROPERTY CXX_COMPILER_LAUNCHER
        "${Python3_EXECUTABLE};${CMAKE_CURRENT_LIST_DIR}/state_compile.py;${NEO98_STATE_OPT}")
    target_compile_options(runtime PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-gdwarf-5;-fstandalone-debug>")
    target_compile_definitions(runtime PRIVATE NEO98_STATE_PROBE)
    target_compile_definitions(fex PRIVATE NEO98_STATE_PROBE)
    target_sources(runtime PRIVATE "${root}/tools/host_state_alloc_linux.cpp")
    target_link_libraries(neo98 PRIVATE z)
    foreach(function malloc calloc realloc free posix_memalign aligned_alloc)
        target_link_options(neo98 PRIVATE "-Wl,--wrap=${function}")
    endforeach()
endif()
