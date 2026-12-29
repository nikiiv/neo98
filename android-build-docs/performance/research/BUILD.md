# Native build audit · c03de55

Read the active compile_commands.json in build/android/native, not the
obsolete single-activity cache. NDK 29 targets aarch64-none-linux-android35
for the API 36 app. 368 records in the debug database. Runtime, JNI, renderer,
FEX adapter and DOSBox Pure C++ already use -g -O2. DOSBox explicitly sets
NDEBUG. Debug keeps assertions in the main runtime. The generated release
graph selects RelWithDebInfo (-O2 -g -DNDEBUG). No explicit app CPU tuning,
sanitizer, LTO or frame-pointer switch on guest.cpp or host_vulkan.cpp.
FEXCore Context.cpp separately uses -O3 -DNDEBUG -fomit-frame-pointer
-march=armv8-a+crc. Vulkan shader generation runs host glslang, runtime
shader creation links the static arm64 shaderc archive. Unicorn serves
segmented fallback, DOSBox uses its interpreter. See platform/android/CMakeLists.txt.

The debug build already has compiler optimization per A21. A release switch
alone has no established benefit. Recheck link lines, symbols and loaded
libraries on the comparison APK. Preserve the debug path.

Profile uses a local debug signature and run-as. AGP actually chose the Debug
native graph for this debuggable variant. CMake explicitly adds NDEBUG and
frame pointers to the optimized runtime, FEX adapter, renderer and activity.
Confirmed on guest.cpp and host_fex_cpu.cpp in generated Ninja files.
FEXCore itself remains separately compiled, including -fomit-frame-pointer
on 73 of 161 dependency records. Symbol sidecar built at
build/android/app/outputs/native-debug-symbols/profile/native-debug-symbols.zip.
Use assembleProfile for sampling and add -Ptimings to opt into CPU counters
and Vulkan timestamp queries. assembleRelease keeps its normal unsigned,
non-debuggable package. Neither build adds a signing secret.
