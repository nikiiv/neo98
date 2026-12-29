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

## Files outside source control

Use the Gradle invocation in platform/android/README.md. Substitute the task:

| Task | Output | Use |
| --- | --- | --- |
| assembleDebug | app/outputs/apk/debug | baseline or debugger |
| assembleProfile | app/outputs/apk/profile | locally signed with symbols sidecar |
| assembleProfile -Ptimings | same | timed only, separate CMake cache key |
| assembleRelease | app/outputs/apk/release | unsigned production-oriented artifact |

Copy the profile artifact before building its timed twin. The local SHA-256
inventory under build/android/perf is

- baseline.apk `14794b107d1e0d4c9fbd47e167acebe398390eb7d0a4ae725d8b219a8870f647`
- control.apk `575cae8f1a4ea4be2d95d25c25b82bcc88b00188b9aabb457587cf6395742728`
- timed.apk `0ae0cce4e0cad4b78eeedfabe3517884814a595397445554a93164c369a78d0c`
- native-symbols.zip `652c1f285383d2f5409cd288f8c56d74f0f230fa10a3d986d019e47f0dc1255f`
- baseline.so `e56c0c9b953c3e8916f094be9a1e4b73903b8531454e3a63a7236139cd2351d7`
- control.so `66fdacfc719ea75f12d95cb51f100dac38c4061690b02c71721ff7c8547462a7`
- timed.so `3e16526b28e7a4c394db6b67b6d066891235584fb2e5bb88ed08e4a5d303da2d`

## EXP-002 · control

In the repo's isolated Gradle home the uninstrumented profile had 254
C++ commands with frame pointers. The single assembler and 113 DOSBox
records have their own settings. The timed build adds only the counters
macro on the matching graph. The original release log initially failed
with an uncached lint artifact. Retry succeeded without skipping lint.
No newer NDK required to compare. Release signing stays a separate step.

Debug baseA, sampling nativeA and opt-in timedA on the tablet with the same
driver. See [table](../reports/RENDERER.md). Three fresh processes per build.
At 1280×1024, 820 Vulkan draws of two triangles with group four, the control
profile moved from 16.97 to 16.87 ms and p95 from 18.18 to 18.82 ms. The
instrumentation variant hit 16.29 ms. Case-to-case drift was larger than the
0.55% apparent improvement. Keep it as a profiling target. Binaries must be
compared from a single AGP configuration directory. Check the ELF Build IDs.
A stale shell selection produced convertA (controls again, all identical
symbols). This explains why versioned paths matter.

The source-attribution Profile APK built offline with -Ptimings. Its packaged
library contained writable_reads. The following plain assembleDebug passed
and its packaged library omitted this string. The normal Android benchmark
executable linked without AndroidProfile::Report on the plain graph.
Keep the APK and NDK library Build IDs paired even when stripping symbols.
