# EXP-016 · x86 SDK control on the same Vulkan backend

PERF-010, option D. Source 7d7e200 plus a temporary provider selection and
the depth correction below. Hypothesis: the SDK may reduce transitions or
runtime CPU even under FEX. Require matching input, image and work before
interpreting the timing. Both guests are x86. This is a feasibility control,
not a measurement of ARM64 native COM. No APK for distribution.

## Build and isolation

Private files below build/android/perf. Keep dxlayout.c, rebuild16.py,
dxlayout/runtime.c, dxlayout/stack.s and stat16.py with the captures.
Generated SDK headers required in build/sdk/include. On this Mac use
python3 -B build/android/perf/rebuild16.py. A second build in replay16
matched the three private binaries byte for byte after fixing import and
object ordering (PISSUE-028). For a clean reconstruction:

1. Compile dxlayout.c for aarch64 and i686 Windows MSVC via Clang -S
   -emit-llvm. Compare constants for sizeof, offsetof and pointer width.
   For x86 only, shadow windows.h with unsigned int size_t and 32-bit
   pointer aliases. Omit the ARM64-specific unwind and context declarations
   that have no x86 types. Map Get/SetWindowLongPtrA to Get/SetWindowLongA.
2. Build all nine sdk/dx/ddraw C files with -DNEO98_DDRAW_BUILD,
   --target=i686-pc-windows-msvc -O2 -ffreestanding -fno-builtin
   -nostdlibinc -fno-stack-protector and the private header first.
   Add sdk/dx/dxguid.c and test support for float math, division and
   stack probing. Generate import libraries from llvm-nm undefined stdcall
   symbols with llvm-dlltool -m i386 -k. Link with lld-link /machine:x86
   /nodefaultlib /timestamp:0. DLL entry DllMain@12. Export only
   DirectDrawCreateEx for this demo. Imports include MSVCRT for memory
   and math and NEO98DX for device operations. Private test toolchain
   and CRT shims are unsuitable as a supported guest SDK.
3. Build tools/d3d_demo.c twice, Windows subsystem entry mainCRTStartup.
   D16M.EXE loads DDRAW.DLL. D16N.EXE changes only the LoadLibraryA
   string in a scratch source copy to NDX16.DLL. Check the mapped modules.
   No changes to Windows files, DirectX installation, game or real SDK.
4. Baseline pc15.apk refuses NEO98DX in an x86 process (N1). In an
   isolated Profile PC build only, allow the flat DxDriverModule provider
   for the FEX test process in Application::NativeModule. Leave both
   PE architecture checks and ARM64 builtin selection intact. Use only
   trusted fixtures. This temporarily exposes the whole driver to x86 in
   that package. There is no general memory, identity, surface aliasing
   or callback safety approval. No such override in tracked code.
5. probe16.apk reproduced loss on EndScene twice (N2, N3). Correct the
   D24S8 width in DxSurfaceView. depth16.apk ran the comparisons below.
   Extracting the same calculation into Direct3DState::DepthBits with
   compile-time tests was then checked on emulator M7/N7 (shared16.apk).
   Restore normal routing, build all three variants, run Debug M8 on
   the emulator with the Microsoft runtime. All three final libraries
   lack DX probe and full-clear telemetry markers. The NDK uses its
   API 35 native platform for the API 36 app as in research/BUILD.md.
6. In a new test directory provide only the three test files. Save the
   package and launch file first. Use the measure selector at 60 Hz
   1280x1024 through SetupActivity. Command line "still hal 16 1280x1024
   frames=600" for standard HAL, omit hal for T&L. Both request D24S8,
   DXT1 floor, cube map, bump map, alpha palette, gamma and the same
   fixed scene. Save process-scoped logcat Neo98:I and one steady screen
   per run. Wait for D3DDEMO done and normal exit before relaunch.
   Remove only those three verified files and the new directory's
   generated index, then restore and verify the prior package and selector.

## S9 evidence

SM-X910 Adreno 740. MS1 NS1 NS2 MS2 MS3 NS3 then NT1 MT1 MT2 NT2
NT3 MT3. M = Microsoft, N = x86 SDK, S = HAL, T = T&L. All 12 ran 600
frames and exited. Use build/analysis-venv/bin/python -B
build/android/perf/stat16.py on dxlayout/*.log and matching PNGs.
Drop the first and last samples. Take deltas of cumulative frames, calls
and readbacks and sum complete interval counters. Require one readback per
frame. Divide by the frame delta, then take per-column medians of three.
These are guest loop rates for a static scene, not unique displayed FPS.

| Run | Guest/s | ms/f | Worker CPU | Guest JIT PC | Runtime DLL | MSVCRT | Residual CPU | Gates/f |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| MS | 59.993 | 16.67 | 13.387 | 1.040 | 0.956 | 0 | 12.346 | 149.06 |
| NS | 59.993 | 16.67 | 13.998 | 1.018 | 0.038 | 0.920 | 12.982 | 7.03 |
| MT | 60.000 | 16.67 | 14.261 | 0.358 | 0.336 | 0 | 13.938 | 164.06 |
| NT | 60.000 | 16.67 | 13.969 | 1.119 | 0.030 | 1.028 | 12.887 | 7.03 |

CPU ms/f. Runtime DLL is DDRAW + D3DIM700 or NDX16. Zeros mean no hits.
Guest includes CRT work. Residual is worker CPU less generated code,
including FEX and host dispatch, kernel and driver work. Gates are
ordinary FEX syscall visits of all types. Guest JIT execution is distinct
from compilation (0.016/0.003/0.002/0.002 ms/f scoped wall time).
Fewer transitions did not guarantee lower total time. Looking at NDX16
alone would miss almost all the work in its translated C library.

| Run | Vulkan draws/f | XYZRHW | Primitives | GPU ms | Download ms | Wait inside | Draw ms | Pacing ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| MS | 280 | 280 | 9232 | 2.798 | 6.642 | 3.254 | 1.009 | 6.836 |
| NS | 18 | 1 | 10470 | 2.174 | 5.861 | 2.833 | 0.807 | 5.832 |
| MT | 18 | 1 | 10476 | 1.910 | 5.624 | 2.591 | 0.804 | 9.501 |
| NT | 18 | 1 | 10476 | 2.186 | 5.840 | 2.812 | 0.807 | 5.815 |

Separate wall scopes and GPU timestamps overlap. Microsoft used 13 and 16
DP2 packets/frame respectively. SDK uses D3dDrvRun. Compare Android RGB
captures 2960×1848 in the centered 5:4 content, inset two pixels and
excluding the top sixth for variable counters (x 327..2632, y 308..1845).
All three T&L pairs identical there. Standard HAL mean absolute differences
R/G/B 0.246/0.337/0.338 per 8-bit channel, worst 82 in all pairs.
No equivalence claim outside that crop or across other scenes.

The emulator HAL runs M2–4 and N4–6 at 240 frames gave 45.36 vs 60.00
guest/s. The submitted work changed radically. The SDK's Submit forwards
model coordinates to the backend under usual light counts even on HAL,
while Microsoft feeds screen-space batches. Reject this as a native
runtime speedup. StarLancer already supplies XYZRHW at the API boundary.
The best matched pair is T&L. Its rates are capped, the SDK uses more
guest CPU, and separate whole-worker medians differ by only 0.292 ms.
Neither the S9 nor emulator demonstrates an FPS case for a bridge.

## Artifact identity

Private APK SHA256 digests:

* probe16 9ec95d55db7c254b333301135bff7712b0d62b7399dda92cbe0d9b604af14f54
* depth16 8250ee934902e9c3bd6bf5620de4164597df6cad98bd088f851bf5228e04e975
* shared16 cfdeffe268dbe289acae95c53b755aa7b83e4d240c0072fa1123d348f5607d92
* M8 Debug a84c277c862ef9053087e79fbd1c624a4ecd934e2a7d491b10d19880e6798fa2
* restored on both devices 14794b107d1e0d4c9fbd47e167acebe398390eb7d0a4ae725d8b219a8870f647

Private PE32 SHA256 digests:

* D16M.EXE 35ec7baffeca7538b3a69cc4714242a5c16520dc1da781146d9a97813e946b55
* D16N.EXE 035b2b30f88a997c117ea496167a31ca0362a366ef12050b8bfc4d28d3b55a39
* NDX16.DLL b6aa4bd853950a98526dbcee8a8cc74e75c0bd0009099d0a8efc7559f1e0a951
