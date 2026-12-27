# Android feasibility notes

Source baseline `e4030fd`. These are source inspections and proposed experiments. No Android runtime result has been recorded.

## Build hosts

Use [Android 16 SDK platform 36](https://developer.android.com/about/versions/16/setup-sdk) and arm64-v8a. Proposed baseline is a debug APK built by the Gradle wrapper with JDK 17, AGP 8.10 and Gradle 8.11.1, NDK r28 or newer and [NDK CMake](https://developer.android.com/ndk/guides/cmake). Pin exact revisions after a clean build on each host. Inspect all packaged native libraries for [16 KiB alignment](https://developer.android.com/guide/practices/page-sizes) and test page protection separately.

| Output | Apple Silicon macOS | x86-64 Linux |
| --- | --- | --- |
| Host tools | Xcode command line tools, Python 3, glslangValidator | GCC or Clang, Python 3, glslang-tools |
| Windows and DOS fixtures | Homebrew mingw-w64 and nasm | gcc-mingw-w64-i686 and nasm |
| Android APK | SDK command-line tools, platform-tools, Build Tools 36, NDK, CMake and Ninja | Same revisions for Linux |
| Desktop regression | Existing Mac app and FEX tests | Existing Linux app and Vulkan tests with X11 |

Use separate output trees for desktop, Android and guest binaries. Keep host Python generators and shader compilation outside the Android target. Audit [native_app.py](../../tools/native_app.py) for generated inputs and runtime source selection before extending [CMake](../../CMakeLists.txt). Preserve the desktop entry points. Cross-building the APK and executing ARM64 code are distinct checks. See [emulator acceleration](https://developer.android.com/studio/run/emulator-acceleration) and [Linux host requirements](https://developer.android.com/studio/install).

The [Mac smoke run](../execution/SMOKE.md) used the installed Corretto 17 alongside the default Java 25. The initial SDK installation covers emulator tools and image only. Gradle, NDK, CMake and platform build packages still need verification for stage 1.

## CPU

[The FEX adapter](../../tools/host_fex_cpu.cpp) uses patched FEXCore, a 4 GiB guest address window, Mach calls and signal handling. Start from the [pinned sources](../../fex/dependencies.json). Separate guest address translation from Darwin memory, thread context and code cache management. Validate Android executable memory transitions and instruction cache synchronization in a normal app process. Test a known x86 return value, a branch, a call/return, code invalidation and a guest page fault. Log FEX block execution so a fallback cannot pass this gate. Repeat on 4 KiB and 16 KiB hosts where available.

## Graphics

[HostVulkan](../../tools/host_vulkan.cpp) already handles Glide and D3D. [Presentation](../../tools/vulkan_present.h) includes Xlib. Isolate that dependency before linking even an offscreen Android test. Prove a readback first, then use an Android native window and VK_KHR_android_surface. Destroy and recreate the surface during pause/resume. [Runtime shader compilation](../../tools/vulkan_program.cpp) looks for Linux shaderc libraries. Link an Android build of shaderc for generated programs and test separately from precompiled fixed-function shaders.

## DOS

[Neo98's libretro host](../../tools/host_dos_vm.cpp) copies a shared library per slot and opens it dynamically. Reuse the patched source preparation in [build_dosbox_pure.py](../../tools/build_dosbox_pure.py) and isolate desktop compiler flags. Investigate packaging [DOSBox Pure](https://github.com/schellingb/dosbox-pure) as one ARM64 native library with one active instance first. Verify build flags, callbacks, filesystem mapping and teardown before attempting multiple independent sessions. Start with the normal interpreter to isolate dynamic recompilation. Run a small NASM COM program that prints a marker, reads a key, writes a file and exits. Check a second run for stale state, then exercise VGA graphics and audio callbacks. This path does not validate FEX.

The [pinned DOSBox Pure](../../unicorn/dependencies.json) source is fetched by `unicorn_dependencies.ensure` on demand. Its [Android.mk](https://github.com/schellingb/dosbox-pure/blob/73e03aa145e0549ed4d5a20f8e65532714da33f5/jni/Android.mk) already selects the ARM64 dynamic recompiler. Compare its source list with the Neo98-patched build. Use [dos_probe_fixture.asm](../../tools/dos_probe_fixture.asm) mode G for T → 13 → 12 in PROBE.OUT after key events and mode S for scan codes in SHIFT.OUT. Compare interpreter results before enabling the recompiler.

## Graphics workloads

Build each guest as x86 Win32. Record source revision, modifications, toolchain, binary digest and required DLLs. Confirm a working desktop reference before classifying a failure as Android-specific. Keep third-party downloads outside the repo pending license review.

| Path | Workload | Evidence |
| --- | --- | --- |
| DirectDraw | [Flip pacing fixture](../../tools/ddraw_flip_pace_fixture.c) | Compare flip intervals and progress against the same desktop workload |
| Direct3D | [DEMO3D](../../tools/test_d3d_demo_guest.py) | Compare deterministic stills and gamma changes using the existing pixel checks. Verify DX9 prerequisites first, since the runner can skip successfully |
| External Direct3D 9 | [Microsoft Tut02 Vertices](https://github.com/microsoft/DirectX-SDK-Samples/blob/main/C%2B%2B/Direct3D/Tutorials/Tut02_Vertices/Vertices.cpp) | Blue clear and colored triangle. Check Win98-compatible imports and subsystem version before use. The supplied Visual Studio project may require adaptation |
| Glide 2 | [Glide fixture](../../tools/glide_fixture.c) | Match the second frame's patch grid, linear framebuffer writes and GLIDE debug readbacks. Confirm the native GLIDE2X provider |
| External Glide 2 | [3dfx test00.c](https://sources.debian.org/src/glide/2002.04.10ds1-12/glide2x/sst1/glide/tests/test00.c) | Build with test helpers and Win32 Glide imports. Check clear, swap and key exit against a desktop capture. Do not bundle a hardware driver |

For each mismatch compare guest logs, Vulkan offscreen readback and the displayed screenshot in that order. A correct offscreen buffer with a broken screenshot points to presentation. A correct picture without an FEX execution trace leaves CPU translation unverified.
