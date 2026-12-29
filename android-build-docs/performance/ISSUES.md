# Performance issues

## PISSUE-001 · IN PROGRESS · High

Reproduce with a measured flight and compare displayed, frames and actual
present stamps. Acceptance needs distinct displayed guest images. Prior
reports count successful Android posts and actual layer presentations even
when they repeat content. Presenter::Publish replaces pending images and
the worker posts without a guest sequence. Correlate guest identity to
actual display before claiming unique FPS. Close with a dropped/repeated
frame test and device verification.

## PISSUE-002 · IN PROGRESS · Medium

On c03de55 repeat the same Instant Action inputs. B1280-2a recorded
816 draws/frame versus 562 in B1280-1. AI, starting orientation and
encounters vary. Blind before/after FPS is confounded. Match input,
HUD state, thermal range and work per frame. Use a deterministic Vulkan
fixture to isolate rendering and keep the game as the acceptance gate.

## PISSUE-003 · PASSED · Medium

B1024-d mixed title and combat. Reproduce by trying to restart with a cursor
offset from another screen size, then waiting through timeout. Expected a
second flight. Actual log ended in 640×480 menu with a gap in layer output.
Discarded. Capture now refuses mixed modes, lost focus, late input, short
telemetry and nonoverlapping timestamp buffers. B1024-f accepted and
B1024-d rejected by combat_summary.py. Check cockpit shots, especially 640.

## PISSUE-004 · PASSED · Low

Offline assembleRelease failed in lintVitalAnalyzeRelease with the missing
31.10.1 lint-gradle dependency. Retried with network on the existing cache.
See release-original.log and release-online.log under the private evidence
root. Full assembleRelease passed including lint, unsigned output preserved.

## PISSUE-005 · Low · PASSED

Starting the first native test binary on the AVD failed to load
libc++_shared.so. The APK runtime is statically linked. Use the same
NDK driver with -static-libstdc++ on the probe. Three 24-case runs on
each target completed with Vulkan and real synchronous readback (EXP-003).

## PISSUE-006 · Medium · IN PROGRESS

Repeat a timed flight on this One UI tablet and run simpleperf stat -p PID
with cpu-clock. Kernel samples were denied, suggested cpu-clock:u failed
with unsupported modifier. Need on-CPU time by code path. Use application
timers and /proc per-thread ticks pending a separate userspace sampling
test. See research/PIPELINE.md. Avoid tracing an entire control window.

## PISSUE-007 · High · IN PROGRESS

Run the offscreen 16-bit fixture at 1280×1024, 820 small quads, group four.
Expected room in 16.67 ms, observed 16.13 ms before guest logic. Timed Vulkan
attributes several ms to conversion. Suspect table lookups at every pixel
and near-peak memory traffic. Verify with a lossless conversion A/B and
the real app. Do not remove synchronization.

## PISSUE-008 · High · IN PROGRESS

Build -Ptimings. In cockpit T1280-A reports ~37 ms translated scope versus
a 19.8 ms frame on a single guest worker. Inclusive ExecuteThread intervals
span nested translated callbacks and scheduling. Use exclusive samples or
a per-host timeline before adjusting x86 cost. Preserve budget and fault
semantics. See EXP-004. Stage duration is diagnostic only.

## PISSUE-009 · Low · PASSED

The shell runner copied the prior control via an old AGP hash despite
a successful assembleProfile after the source change. Same Build-ID, same
checksum, same code. convertA is a repeat control. The APK digest and
Ninja commands identified the new profile library (3r* instead of 5*).
Verify per SO and APK, then pass the exact library path. No code change
or speed claim from the stale run.

## PISSUE-010 · High · IN PROGRESS

The offscreen workload was faster for several common paths, yet actual
RGB conversion alone did not improve median 1280×1024 cockpit measurements
(EXP-005). Run F1280 A/B/C with the same signed APK selector and compare
against C1280 A/B/C. Expected ≥1 ms/frame per synthetic stage, actual 0.05
guest FPS by median. Confirm surface masks and where the readback blocks,
including host-visible locks. No production color variant kept. Do not
discard shadow bytes or bypass the guest copy in an attempt to fix it.

## PISSUE-011 · High · IN PROGRESS

Run renderer_bench.cpp mixed and writable under the same library at
1280×1024. The earlier synthetic loop reused a read-only target. EXP-008
found one potentially writable lock per frame. Expected similar cost if the
renderer only waited for the fence. Actual light case 12.512 vs 15.442 ms.
The writable flag invalidates the target. Subsequent reuse can require
reconstruction and upload even with unchanged data. EXP-009 now exercises
both paths. Measure rotation frequency and real guest edits before deciding
whether the workload represents each encounter.

## PISSUE-012 · Medium · IN PROGRESS

Run the 24-case fixture A–B–B–A–A–B on idle shell, starting cold. Expect
repeatable orderings. Observed 6.95–12.52 ms for one control at thermal 0
(EXP-007). Thermal status misses short-term driver and scheduling changes.
Retain trial ranges, check clocks under load and repeat closer pairs.
Reject improvements smaller than trial variation until attributable.

## PISSUE-013 · Medium · IN PROGRESS

Repeat a three-flight renderer comparison using EXP-006. Expected faster
point sampling to free a CPU core fraction and improve throughput. Second
thread load dropped, yet median guest cadence fell ~1.7% while 1% lows
improved. Possible separate scheduling or governor response. Grouping and
flight variance prevent causal attribution. Reverted. Verify with a standalone
columns-only counterbalanced APK test and per-thread core residency.

## PISSUE-014 · High · IN PROGRESS

On the S9, replace the stopped control APK with the timed profile build
using adb install -r, hash base.apk, launch, then compare the running
package path and log against that build. D12 started without the requested
counters and the installed digest after startup belonged to the earlier
control. Expected the new package across launch. A previous streamed
reinstallation had timed out. A delayed replacement is possible, cause
unconfirmed. Discard D12. Guard each launch with a second installed digest
check and require stage lines in diagnostic captures. D12b passed both.
A successful install message alone does not establish which binary ran.

## PISSUE-015 · High · PASSED

Capture a timed 1280×1024 introduction and run stage_summary.py --intro.
D12b spent 5.587 ms/frame reconstructing and staging color before a
full color overwrite every frame. Expected to keep CPU-visible Lock
contents and avoid reloading pixels the guest immediately discards.
A writable lock invalidates residency and Begin lacked knowledge of
the following Clear. EXP-012 passes the full-target overwrite test. DV12g recorded zero restorations, DP2 fell to 1.930 ms/frame and all 36 synthetic images matched.

## PISSUE-016 · Medium · PASSED

On the API 36 ARM64 emulator, try an 8×8 RGB32 target with indexed
set and no palette. The full-clear hint should only skip pixel work for
ordinary RGB. The first EXP-012 candidate v12.so rejected Begin but
accepted BeginColorClear. Skipping Texture::Decode skipped its validation
of the palette and block formats. The initial throwaway harness exited
with SIGSEGV after omitting the promised clear and release. A corrected
test with the clear and proper lifetime reproduced the acceptance mismatch
without crashing. The final v12g build keeps indexed and FourCC surfaces
on the existing path. The new rejection assertion in tools/test_vulkan.cpp
passed alongside depth, lock and target rotation checks in the emulator.

## PISSUE-017 · Medium · BLOCKED default Mac GPU

Run tools/test_metal_passes.py in this Mac command session. Expected
HostMetal::Install to return a backend. The test stopped at line 58,
including with device access outside the sandbox. An independent
Objective-C check returned nil from MTLCreateSystemDefaultDevice while
MTLCopyAllDevices enumerated an M2 Max with a working command queue.
Cause of missing default GPU unknown. An isolated copy selecting the
enumerated GPU in build/android/perf/metal12/enumerated.mm passed the
same test with Metal validation and ASan/UBSan, 18 passes and 27 batches.
Production Metal source unchanged. Recheck unmodified test in a graphical
Mac session before platform sign-off.

## PISSUE-018 · High · IN PROGRESS

Replay a 47 s timed intro on the faster renderer. Expected the presenter
to receive each successive completed flip once. DF13 posted only 0.896
changed HalPresents values per guest frame and 0.097 repeats. D12b
had 1.000 and 0.024. No pending image replacements in either. The
Android loop polls publication on a separate 16 ms interval around
app.Pump(8). USER also updates its serial for scanout and non-Flip writes.
Possible phase drift or additional publication between flips. A repeated
guest serial can include other pixel changes. Never filter all same-serial
updates. Vulkan-only DV12g also saw 0.916 changed serials and 0.096 repeats per guest frame. Align guest flip, publication and actual presentation before attributing these stalls.

## PISSUE-019 · PASSED · High · DX attribution

On d367c4a run stage_summary.py --intro on DV12g. The translated timer
surrounds ExecuteThread including nested callbacks, other Runs and waits.
A sum of these durations overstates replaceable guest CPU. Require sampled
executing JIT PCs and a separate control before assessing runtime changes.
[Investigation](native-directx/PROFILING.md). Resolved for the selected
single-process protocol. Three PC runs separated executed translations
from host time. Median DDRAW and D3DIM700 CPU 0.265 ms/frame.

## PISSUE-020 · PASSED · Medium · Repeated vertex copies

Run dx_summary.py on PC14a. At 536 draws/frame the HAL reads 10.28 MB
of vertices, 10.23 MB already copied in that packet. HalDrawPrimitives2
grows the scratch buffer and rereads from vertex zero for each new high
index. Expect bounded work proportional to the vertices needed. Test a
selective change against equivalent geometry, access failures, reordered
and indexed draws. Do not relax guest memory checks.

[EXP-015](experiments/EXP-015.md) kept prefix validation, staged spans and
preserved indexed origin. PC15abc median 124,572 bytes and 1.608 ms DP2.
Seven emulator scenes and the sanitizer control passed.

## PISSUE-021 · PASSED · High · Missing device methods

In COM14a, require that vtables reside in a DX PE. QueryInterface and
CreateDevice were seen but device draw counts were empty despite Vulkan
traffic. COM14b verifies an IUnknown entry pointing into DX for heap
vtables, plus actual method target. Found 551.37 API draws/frame. Verified
the classifier on DEMO3D HAL and T&L (native-directx/PROFILING.md).
Log only recognized full GUIDs since slot 4 can also be a callback.

## PISSUE-022 · PASSED · Low · Profile activity launch

Launching a Profile build via the debug-only launch.py produced an
Android permission error instead of starting DEMO3D on emulator-5580.
Only Debug exports MachineActivity. For Profile keep the selector and
start the exported SetupActivity, as on SM-X910. Both emulator scenes
ran, exited normally and the original package and selector were restored.
No change to the export policy.

## PISSUE-023 · PASSED · Medium · SDK control headers

Compile the layout probe against build/sdk/include for i686-pc-windows-msvc.
Expect PE32 pointer types. The ARM64 header defines 64-bit size_t and
pointer aliases and exposes ARM64 context functions. dxlayout-i686.log
shows Clang's conflicting size_t error. For EXP-016 only, adapted an
isolated copy. Verified 4-byte pointers, 124-byte DDSURFACEDESC2 and all
nine sources compiled. The released SDK remains ARM64 only.

## PISSUE-024 · DEFERRED · High · SDK driver unavailable to x86

With pc15.apk, start the x86 D16N demo. The local PE32 SDK library needs
NEO98DX but fails to load with 126 (dxlayout/N1.log). Expected for the
product. NativeModule in src/x86_app.cpp separately reserves this provider
for ARM64, even if a native route is requested. Diagnostic-only FEX provider
exposure reached device creation, never loading an ARM64 PE in an x86
process. Removed after control. Do not ship this override. A real feature
requires preflight, guest memory and process ownership checks and the
fallback in native-directx/ARCHITECTURE.md.

## PISSUE-025 · PASSED · High · D24S8 rejected by Vulkan on the SDK path

Run D16N with probe16.apk, still hal 16 1280x1024 frames=240. Expected
a rendered scene. First EndScene returned 0x887601c2 in N2 and again in
N3 with plain nodxt. DxSurfaceView counted the full 32-bit pixel as
depth, plus eight stencil bits. BeginBatch refused this impossible width.
The shared DepthBits routine counts the Z mask or subtracts stencil in
both drivers. N4–N6 completed 240 frames each, all six S9 SDK runs
completed 600 each. Shared-helper reruns M7/N7 and plain Debug M8 passed
on the AVD. Compile-time checks include D16, D32, D24S8 and X8D24.
Actual ARM64 Windows guest on Metal remains untested.

## PISSUE-026 · IN PROGRESS · High · Standard HAL image discrepancy

Compare EXP-016 MS and NS screenshots. Expect the same fixed image below
the text. All three S9 pairs differ, up to 82/255 per channel. Microsoft
submitted 280 XYZRHW draws and SDK submitted 18, mostly XYZ. Different
transform, lighting and clipping paths are likely contributors. T&L
pairs matched exactly in the comparison region. Do not treat the HAL
controls as interchangeable. Isolate transforms and clipping with the
SDK D3D fixture before reconsidering general substitution.

## PISSUE-027 · PASSED · Low · Fixture cleanup

Removing just the three test binaries left rmdir failing because a newly
created fixture directory also received a .neo98-index. Verified only
that generated index remained in the new test folders. Removed it,
removed the directories and separately checked both APKs and selectors.
Final AVD reruns included the index in cleanup. Never apply this to an
existing installation directory.

## PISSUE-028 · PASSED · Low · Local control rebuild hashes

Rebuild the EXP-016 PE fixtures into a fresh directory. Expected identical
hashes. All three differed. llvm-readobj showed the order of imports varied
because Python iterated a set. Pinned library and object order in the
local build recipe. cmp passed on D16M.EXE, D16N.EXE and NDX16.DLL in
replay16 against the measured files. No product build change.

## PISSUE-029 · PASSED for root-only sleep · High · Game slower when launched from Explorer

On SM-X910 at 20328b1 launch the desktop and double click StarLancer,
then Instant Action. Expect similar throughput to the direct test. DESK17a
produced 46.62 layer/s and 18.59 low. The earlier direct DP15abc median
was 58.81 and 27.10. Android sleeps 2 ms after each pump if the root
process waits for messages, regardless of children's work. Explorer can
be idle while a child renders. Test with the existing SystemRunnable
check used by the desktop hosts. Keep the guest clock and idle yield.
[EXP-017](experiments/EXP-017.md) improved desktop median to 54.79/s
in three trials. Direct check on the original APK was 58.32. PISSUE-033
tracks the residual gap.

## PISSUE-030 · PASSED · Medium · DX counter ignores child processes

Same reproduction. Expected guest Flip activity. DX stayed at zero
throughout DESK17a despite Vulkan draws, submissions and readbacks.
The Android host sampled only the root Application's hal_presents.
Test a machine-wide monotonic counter with unsigned deltas. Preserve
per-process HalPresents and avoid a negative jump after a game exits.
FIX17a/b/c logged 54.56/55.69/55.26 guest events/s. Normal exits to
the desktop showed stable cumulative counts 4915, 9790, 14736. No
counter reset or spike when a child exited.

## PISSUE-031 · PASSED · Low · Direct-only harness assumptions

Run the intro collector through a desktop shortcut. Earlier clicks
invalidate the single-press test and the quit assertion expects the whole
machine to exit. DESK17a returned to the desktop correctly, but the
direct-only quit assertion failed. Select only presses since the raw
pre-tap marker, reject extra presses and verify the desktop survives.
Eight analyzer tests passed, including multiple desktop launches in the
same log, a second click inside the measurement and missing guest frames.
DESK17a/b/c were measured with the current marker check. DP15abc and
V12abc still give the original medians.

## PISSUE-032 · PASSED · Medium · Repeated round exit

With DESK17b and c in the same game process, after the second capture
press Escape and use the previously working relative swipes for Leave
Mission. The option screen remained open instead of returning to the
title. Reopening it and repeating the gesture after the countdown appeared
also failed. Windows received exclusive clicks. The in-game pointer is
absent from the captured menu. Unclear whether the input state or swipe
target changed across rounds. Evidence in DESK17c-menu-exit, retryleave17
and retryescmenu2. All exit attempts were after the measured window.
Waiting was unnecessary. Escape, then use a screenshot to measure the
remaining pointer displacement. In this round the pointer was already
near the lower edge after the first positive move. Final relative move
(+83,+151) positioned it over Leave Mission. Click returned to the title,
then normal quit returned to Windows. Evidence repro17/cur17*.png. Avoid
assuming one fixed swipe works across rounds. No input code change.

## PISSUE-033 · PASSED for the deadline cap · Medium · Residual shell pacing gap

Compare FIX17abc to the direct protocol. Even with the scheduler fix,
guest rate was 55.26/s vs 59.02/s in DIRECT17a and 58.41/s for the
earlier DP15 controls. A guest parked by PaceFrame can wake before
Android finishes its idle yield. Measure a deadline cap separately.
PISSUE-018 still applies to Android presentation.

[EXP-018](experiments/EXP-018.md) limits host sleep by the nearest
pending display deadline. Guest median 57.29/s and layer 57.19/s.
All three SDK-independent Microsoft runtime trials exited the game
back to Windows. Remaining frame pacing work is tracked in PISSUE-018.

## PISSUE-034 · IN PROGRESS · High · Dense combat drops into the low 40s

S9, 1280×1024, Explorer → StarLancer → Instant Action. Fly and fire
with multiple ships in view. User sees low 40s against a 59+ unique
FPS goal. Older B1280-2a also slows with more draws. Suspect command
cost, fill and/or guest work. Association does not establish cause.
See [EXP-019](experiments/EXP-019.md) for reproduction and controls.

## PISSUE-035 · PASSED after rejecting restart · High · Restart fan corruption

EXP-019. Run 240 frames of D16M.EXE still hal 16 1280x1024 on
API 36 ARM64 AVD Apple M2 Max with batch19.apk. Compare M19 and M19r
with M8 in dxlayout. Expected same floor pixels. Both show a dark
triangular region on the lower right, 18,084 changed pixels including
timing digits. Suspect fan restart emulation or index handling. Reject
this version even though it ends normally. Isolate with explicit triangles.

PISSUE-035 · PASSED with explicit triangle expansion. M19l vs M8
changes only 113 timing pixels in x37..108 y779..786. Same test and
emulator, 27,840 emitted, 39,360 merged, 240 readbacks. No restart
feature needed. The failure is isolated to the discarded implementation,
not proven to be a driver defect.

## PISSUE-036 · PASSED · Low · Multi-stage interpolation

With list19, compare still hal via the AVD DEMO3D.EXE 640×480×32
to deadline18 below the FPS region. Expect identical static geometry.
Seven pixels at x13..66, y1154..1272 differ by ≤7 channel values after
scaling. The suite passes its original thresholds. A cyclic permutation
of each triangle (cycle19) yields the same differences. Keeping the
original fan topology for multiple texture stages (simple19) restores
exact agreement below the text. Likely rounding during interpolated
multi-stage texture reads, precise driver behavior unknown. Keep that
path intact and recheck in combat.

PISSUE-036 · PASSED for stage19. At 640×480×32 still hal changes
only x87..219, y818..832 (text). At 1280×1024×16 only x44..108,
y779..786. All other still images exact. Rejected the cyclic change.

PISSUE-034 remains IN PROGRESS after EXP-019. Three dense samples
per build improve median fence wait 5.48→2.69 ms and guest cadence.
Repeated serials increased. Check PISSUE-018 before acceptance.

PISSUE-018 · IN PROGRESS. G19a–c in EXP-019 posted .100, .165 and
.139 repeated DirectDraw serials per input update during busy scenes
and zero pending replacements. EXP-020 measures a bounded early poll.

## PISSUE-037 · PASSED · Medium · Premature scanout

Replay P20a–d with the early-poll prototype. Expect faster delivery
without more repeats. Actual P20c/d showed .190/.202 repeats per
guest update and P95 33.33 ms under load. A periodic poll can publish
unchanged scanout while awaiting a flip, then the new early path can
present again within the following interval. Suspect phase drift,
with different texture loads across runs. Rejected EXP-020.
Compare the same trials with EXP-021.

## PISSUE-038 · IN PROGRESS · High · Live scene comparability

Repeat Instant Action at 1280×1024, steer toward the enemies while
combat.py injects its scheduled inputs. Expected a comparable camera
path, actually enemy spawn and background vary and the tester also
steers. This affects all current runtime comparisons. Dense exposure
ranges from 0 to 28.1 s in the 30 s windows. Only the script is
logged. Enemies in nebulae were reported, exact interval unknown.
Both blended coverage and draw count can vary independently. Use the
offscreen fixed workloads for isolated renderer cost. Keep live trials
as contextual validation. For the next controlled comparison, separate
manual and automation-only runs and add projected area telemetry before
claiming equivalent fill or a nebula-specific effect.

PISSUE-037 · PASSED after EXP-021 limited the extra polling.
Dense median repeats per update .139 (G19) → .190 (P20) → .007
(W21), P95 25 → 33.33 → 25 ms. PISSUE-018 still open for actual
scanout identity and heavier scenes. PISSUE-034 remains below target.

PISSUE-039 · Medium · IN PROGRESS. EXP-022 pilot coverage22t,
stack 32 identical UV rectangles with a constant diffuse color,
repeat for blend off/on. Expected distinct final RGB565 images.
Both hashed to 096e19b2, so the final signature cannot detect a
lost blend state. Repetition of the same tint and texture converges
after quantization. Change per-layer tint deterministically, repeat
and reject equal signatures.

PISSUE-039 · PASSED. Distinct layer tints plus signature rejection.
Stacked off/on 4328a25e/e48303ae on S9 in all six processes.
Regression test rejects duplicated, missing and warmup results.

PISSUE-040 · IN PROGRESS · Medium. EXP-023 fixed scene. Repeat
six A/B launches via the recorded D16M command. Expected unchanged
guest color conversion. Measured 3.577→4.891 ms/call on unchanged
code as presenter took less time. May consume game CPU headroom.
Suspect placement or frequency response, unconfirmed. Verify with
frequency and CPU time per thread in a repeatable demanding scene.

PISSUE-041 · High · IN PROGRESS. Android has the shared Windows
serializer but no field table. Run machine_layout.py against ordinary
Debug 685r3o1s. Expected zero unknown fields, got 465 guard failures
including function-local and split globals. NDK Clang 21 rejects
the Mac globalopt switch. Investigate DWARF5 and the Linux opt pipeline.
Do not use a partial table.

PISSUE-041 · PASSED for table generation. Opt-in diagnostic build
uses NDK r29 DWARF5 and LLVM 21 O2 without globalopt. NDK backend
rejected external opt bitcode (Invalid record). Use matching LLVM
21 backend. fields2.log reports 961 variables and zero missing rules.

PISSUE-042 · High · PASSED for call discovery. Run the existing
frame guard on libneo98.so. Initial 438 mismatches instead of zero.
The Android linker uses PLT calls even between runtime objects.
Match @plt only for functions defined in the runtime. Eight remaining
site-count differences reviewed in EXP-024. calls2.log zero.

PISSUE-043 · High · IN PROGRESS. AVD save1 launch with allocator
instrumentation crashed before the first frame in host_fex_cpu.cpp
GlobalInit on CPUMIDRs.push_back. The wrapper sent aligned_alloc(4,4)
to posix_memalign which requires pointer-sized alignment. Added
tools/test_state_alloc_linux.cpp regression. Status 134 before,
PASS on emulator using Bionic's actual aligned_alloc. Repeat launch.

PISSUE-043 · PASSED. save2 reached 240 FEX/Vulkan frames and
normal exit after the allocator fix. No changes to FEXCore.

PISSUE-044 · High · IN PROGRESS. AVD save2 reached the 90-present
save request then refused RenderProfile::Totals::Report()::names[0]
as a pointer behind _$d+347. Expected serialization of a literal.
NDK ARM64 emits DW_ATE_unsigned_char for both plain char and unsigned
char. State writer recognized text only as int1s. Add distinct
char1 to avoid treating binary data as a string. Python test checks
both unsigned and signed plain chars. Awaiting live retry.

PISSUE-044 · PASSED for text. AVD save3 serialized the literal.
PISSUE-045 · High · PASSED. save3 refused session_end_context as
a foreign pointer. Android uses a stack-local SessionEnd and Linux
installs its own session_end. Both hook and context belong to the
current host. Mark both host, preserving the fresh callback on load.
save4 got through the field walk to processor serialization.
PISSUE-046 · High · IN PROGRESS. AVD save4 and save5 refuse to
serialize the backing pointer of a shared guest page. Expected a
reference to the owned system VM allocation. At 0001c000, length
4000, backing offset 1c000 in an 110000-byte LinuxSharedMemory
block. Check the relationship to the saved process object and aliases.

PISSUE-046 · PASSED for process discovery. save6 showed one process
instead of two in the object walk. A tagged Bionic allocation passed
the old signed 4 GiB range test against an unrelated guest mapping.
Compare unsigned integer offsets for process and TrueType mappings.
save7 traversed the child process and advanced to locale data.

PISSUE-047 · High · IN PROGRESS. AVD save7 refused the end pointer of
OriginalCountryNames. Expect vector encoding of live KernelName entries.
The generated table used raw fields for NDK libc++ vectors, which call
the offset-16 member __cap_ instead of __capacity_. Check all three
member offsets and verify the resulting field table and live capture.

PISSUE-047 · PASSED. The Android vector layout change produced
1,429 types, 5,399 fields and no uncovered rules. AVD save8 finished,
load1 resumed at frame 91 and ran exactly 150 more HAL frames.

PISSUE-048 · Medium · DEFERRED for production. From a new lab
save once, advance and load from Machine. Expected one quick save
and one pre-load backup. S9 recorded three folders by 12:50:59
(12:50:47, :58, :59). Prepare cannot see NEO98_STATE_KEPT from
the exiting Android process and writes another automatic disk
backup before applying the snapshot. Functional reload verified,
extra storage and latency remain. Before general release transport
the verified backup ID with the private restart and test cancellation,
process death and retention. Keep both backups until then.

PISSUE-049 · Low · PASSED. The staged release check flagged nine
DWARF entry identifiers as German prose during EXP-024. Expected code
identifiers to pass. Use descriptive local names and the existing
per-line SHA-256 convention for the two remaining references to the
DWARF API. Verify with tools/check_release.py --staged and the
Android unit suite. No pattern or directory exemptions.

PISSUE-050 · High · IN PROGRESS. The original 565 test missed
the hardware format used in this scene. Load the S9 quick save with
the timed APK (mask-check.log). The first dithered Vulkan download
has R/G/B/A masks 7c00/3e0/1f/0, matching DisplayFormat in
src/x86_ddhal.cpp. EXP-005 required f800/7e0/1f/0. Conversion costs
4.65 ms/frame in the busy interval. Test bit-exact RGB555 on ARM64
including Bayer phase, padding, RGBA order and saved full colors.

PISSUE-051 · Medium · PASSED. The initial replay parser rejected
A1 as nonoverlapping history. Android returned empty histories while
the restored layer initialized, then supplied a first real history
starting at 92304.847 s before the 92305.815 start. For explicit
windows require coverage of both endpoints and overlap after the
first real history. Keep combat.py defaults. Rechecked A1–3, B1–3.

PISSUE-050 · PASSED for RGB555. All-channel phase test passed
on S9, Apple Silicon and emulator. EXP-026 median conversion
4.65→1.81 ms. Four untimed A/D runs each confirm higher guest
throughput. PISSUE-040 still lacks a causal scheduling explanation.

## PISSUE-052 · Medium · PASSED for diagnosis

Test the hypothesis that unavailable light mapping forces multiple
passes during the saved dip. Follow EXP-027. Expected if unsupported
would be no usable second stage. The S9 handled independent UVs and
the real replay used hundreds of stage-1 ADD operations per frame.
Reject missing multitexture capability as the explanation. The game
also submits repeated geometry with other blends. The specific reason
and cost for those additional draws are still unknown.

## PISSUE-053 · Medium · PASSED for test isolation

Opening StarLancer's main video options with a private 1280×1024
INI and accepting a light-map change also rewrote the resolution
to 640×480. That would silently invalidate the comparison. The menu
cycles through only 640, 800 and 1024 widths on this installation.
Set Xres and Yres in the closed game's private layer, start a fresh
process and check every intro sample. Reject any other render mode.
See EXP-027. No changes to game or platform resolution support.

## PISSUE-054 · Low · DEFERRED

L1 raw layer samples measured at 93540.23 s and the following poll
contained one and 68 valid timestamps without a shared stamp.
Run replay_summary.py --start 1 --end 5 on L1. It correctly rejects
the early history. Expected overlap at every poll. Possible layer
startup or refresh switch, cause unconfirmed. L2/L3 quiet histories
and all three 5–10 s histories pass. Retain the coverage guard.

## PISSUE-055 · High · PASSED

On the original private build, requesting a load discarded the
selected ID across process death and called Last(). Selecting an
older row would restart the latest instead. Pass the exact ID via
the restart activity. After saving slots 10 then 3, loading slot 10
returned to 20261229-150515-00 and the earlier frame on ARM64 AVD.
Preserve boot 3 without an ID for command-line latest-state probes.

## PISSUE-056 · High · PASSED

Open Machine under EXP-024. Expected D: and E: controls. Java returned
before both sections and native code rejected both actions to isolate
the fixed replay roots. EXP-028 restores the shared picker and media
swap. Internal D: reattaches its layered provider after remapping.
AVD verified ISO and CUE, D: read-only and read/write, return, eject,
save, load and completion. Session-only external drives stay outside
the snapshot. Ordinary install preferences are separate.

## PISSUE-057 · Low · PASSED

The seventh tab clipped on the 1080×2400 emulator and mixed auto-sized
labels had uneven baselines. Shorten Save states on narrow windows,
fit labels within their cells and center tabs independently. Verified
all ten rows and tab labels in avproduction28s.png and s9state28s.png.

## PISSUE-058 · Medium · IN PROGRESS

The second slot 10 request in EXP-029 did not change PID. On
media28, PID 2010 paused at 15:40:41.202 and resumed at 41.310.
Both coordinates then became in-game presses at 42.079 and 42.586.
Expected a new process and slot 10 rebuilt. No new sample recorded.
The collector assumed Back opened a stable dialog. The reason for
the immediate dismissal is unknown. Retain the failed B2 attempt,
require a stable pause before using coordinates and check the new
PID, current ID and rebuilt flag. B2r succeeded with the first guard.

PISSUE-058 · PASSED for collector mitigation. The final script
checks the pause log again before the load tap and permits 35 polls.
TA and TB both ran through the revised script and passed new PID,
rebuilt, ID and complete-window validation. Shell syntax and rejection
of invalid slot and poll counts verified. The guard checks pause
state, not dialog identity. Start with a running, focused guest.

## PISSUE-059 · PASSED · High · Unbatched strip particles

At 106cb6a, replay EXP-029 A and B at 1280×1024. Expected adjacent
compatible particles to share Vulkan commands. At 14–16 s the renderer
excluded strips and issued 1,200/1,134 commands per guest frame at
31.94/34.35 guest FPS. Over 900 strips per frame in both traces.
The first EXP-030 implementation expanded all eligible quads to lists.
It fixed much of the explosion cost but the isolated texture sweep
(group 1) got slower. Retained joining only matching filled strips.
EXP-030 strip30. Isolated groups within 3.1%, identical synthetic
checksums, reference strip test passed on S9 and AVD. Three runs
per slot now give 334/322 commands and 53.39/56.49 guest FPS.

## PISSUE-060 · PASSED · Medium · Replay summaries omitted topology

Run replay_summary.py over EXP-029 TA with --start 14 --end 16.
The Vulkan timing logs include topology counters, but prior summaries
dropped them because intervals() only parsed work, snapshot and reuse
rows. This obscured strip pressure without affecting FPS calculations.
test_topology_attribution reproduced 0 instead of 420 with a synthetic
log. Added the topology row and verified 19 summary tests and 1,006.8
strips per guest frame from TA, matching the raw report deltas.

## PISSUE-061 · IN PROGRESS · High · First flyby still misses 60

Replay EXP-030 5–9 s on S9 at 1280×1024. Expected near 60 guest/s.
Observed 44.31 in slot 1 and 48.80 in slot 10. EXP-029 traces show
489/479 pipeline changes per guest present with zero strips. Suspect
alternating blend modes, texture changes or screen coverage. EXP-031
confirmed expensive pipeline switches with no new pipelines during
the dip. EXP-032 reduced actual switches and improved guest rates to
49.54/49.79. Still short of target. See PISSUE-065.

## PISSUE-062 · DEFERRED · Medium · AVD indexed fan throughput

EXP-031 avfly31 on API 36 Apple M2 Max. Compare 480 alternating
3×3 textured fans with and without identity indices. Both yield
the same pixels and 480 commands, yet GPU time is 27.717 vs 0.244
ms. S9 timestamps are 3.962 vs 3.969. Suspect emulator translation
of indexed fan topology, which the nonindexed batcher expands into
lists. Separate topology from index handling before attributing.
Use hardware for device performance estimates.

## PISSUE-063 · PASSED · Low · Screen sleep before replay

After an offscreen sweep without a foreground activity, start a
replay on S9. EXP-032 A1 expected MachineActivity focus. Instead,
NotificationShade had focus, screen black, machine paused. Focus
guard aborted before input, raw empty. Woke and unlocked S9 before
retry. A1r succeeded. Check display state before the next sweep
and preserve the focus guard. Avoid changing system sleep settings.

## PISSUE-064 · PASSED · Medium · Diagnostic pair mismatch

First exp32b/TB attempt. I selected diag32b.apk but left the probe
command pointing at trace32.layout. Expected a rebuilt session.
Instead PID 5113 refused the mismatched build at startup, before
the replay. No user state was loaded. The safety check worked.
Reinstalled diag32b.apk and copied its own layout, verified the
readback, then both TBr and TA reached rebuilt=1. Use one stem
for both files. Exclude TB (empty raw).

## PISSUE-065 · IN PROGRESS · Medium · Variable indexed controls

EXP-032 paired S9 sweep. Expect similar time for input that cannot
batch. Alternating indexed 3px fixed texture median 11.625 → 15.254
ms despite unchanged commands and checksums. Per-pair control
10.936/16.387/11.625 vs candidate 15.403/15.254/10.975. Two pairs
favored the candidate. At 48px two favored control. No consistent
direction across the other indexed cases. Suspect clock or scheduling
effects. The new path excludes indexed geometry but shares BindRun.
Recheck at stable clocks with CPU and GPU timings before attributing
this difference. No claim that all indexed workloads are unaffected.

## PISSUE-061 · Explorer follow-up · IN PROGRESS

[EXP-033](experiments/EXP-033.md) reproduces the flyby shortfall on
221fc2a with desktop slot 2 at 48.32 guest/s and slot 9 at 53.54.
Light maps off still misses the target. Compare the same snapshot at
6–9 seconds for future profiling. The later explosion has substantially
different work counts from the previous direct-launch control.

EXP-035 found no driver pipeline creation at 6–9 s in any of 12
Explorer restores. Despite faster first use, the warm 5–9 s guest
rate remained 49.02/s with light maps and 54.29/s without them.
The cost of switching already created pipelines remains in scope.

## PISSUE-066 · High · PASSED · JIT timer double counting

Reproduce on EXP-034 timed/jit.apk, slot 2, 300. Compare the sum
of stage compile ns for reports 6–9 to the end of report 9 less
the end of report 5 in fex totals compile_ns. Expect equality.
A300_timed reported 2.292 ms/guest present versus 0.456 ms
(84,794,853 ns for 186 frames, 727 translations). Report 7 alone
logged 325.325 ms versus 36.640 ms. This affects attribution and
the estimated ceiling for a translation cache. Guest and layer FPS
are independent counters.

tools/host_fex_cpu.cpp measured the process-wide CompileNs change
at each ExecuteThread return. Guest callbacks can re-enter Run,
so the outer interval charges the inner work again, potentially
in a later report. Treat all earlier Android stage compile numbers
as unreliable, including EXP-031/032. The old stage count measured
returns with compilations, not the number of translations.
Use report-boundary deltas in guest.cpp. The cumulative counters
in the state lab provide an independent check of interval accounting.

S9 A300_fixed matched exactly over 15 consecutive completed intervals
for nanoseconds and translation count. At 5–9 s both report 70,551,453 ns,
623 translations and 0.369 ms/frame. New replay_summary.py check rejects
A300_timed and the synthetic double charge in test_replay_summary.py.
Re-run earlier captures if precise JIT cost matters.

## PISSUE-067 · Low · DEFERRED · First desktop close after game exit

During EXP-034 automation after leaving the instructor scene and
quitting StarLancer to Explorer, sending Alt+F4 via Machine then Enter
opened My Computer twice instead of shutting down Windows. Expected
the shutdown dialog when Explorer owns desktop focus. Reproduced on
timed and fixed builds. See state25/statusTimed.png and statusFixed.png.
Suspect focus or dialog timing across the display-mode switch. No
evidence of a FEX-specific failure. Closing My Computer and retrying
from desktop worked. Verify the dialog visually before confirming.
Investigate separately in a shell/input pass.

## PISSUE-068 · Medium · PASSED · Corrupt Vulkan header can load an invalid enum

EXP-035, initial cache reader on 5576626 plus changes. Set the high
byte at offset 7 in a valid Vulkan version-one header to 255. Expect
a cache miss without a typed read. The first implementation copied
untrusted bytes into a Vulkan struct and compared its enum. Clang
UBSan reported an invalid load of 4278190081 at vulkan_cache.h:37.
A corrupt private file could hit this before checksum verification.

Compare the serialized header against a known-good header using
memcmp with a compile-time size check. Added the exact reproducer to
platform/android/test_vulkan_cache.cpp. Rechecked with ASan and
UBSan and -fno-sanitize-recover=all, including file truncation, changed
device, driver or UUID, length errors, version errors, checksum errors
and preservation of a previously valid file. PASSED. No change to
serialized files or Vulkan commands.

## PISSUE-069 · IN PROGRESS · Medium · Layer pacing during faster flyby

EXP-036 A1–A3 vs B1–B3. Replay slot 2 with warmed pipelines.
Expected stable or better frame pacing as guest throughput rises.
At 5–9 s median SurfaceFlinger 1% low fell from 40 to 36 while guest
rate increased. At 6–9 s both medians were 40. Same 25 ms p95/p99.
The slowest tail of a short 120 Hz layer window is sensitive to
individual missed latches and to the transition at second 5.
Causality open. Check final warm and cold runs, guest progress
and longer intervals before accepting pacing improvements.

## PISSUE-070 · Low · PASSED · Local exit check confused state and return code

While switching builds during EXP-036, a local shell check expected
guest stop status=0. PID 6590 logged status=1 and an empty error
after session ended flags=1 code=0, then exited. See exp36/B/stop.log.
The check read X86::Application::State as the exit code. In
src/x86_app.h 0 is Running and 1 is Idle. The session-end callback
can stop the worker while Explorer is idle. Both are valid here.
Use the committed session code and verify process exit before install.
The subsequent deployment procedure accepted code 0 with no PID.
No app or repository exit behavior changed.

### PISSUE-069 update · IN PROGRESS

EXP-037 C vs A. Warm 5–9 s median returned to 40. Warm 4–19 s
fell 40 → 33.75 and 14–16 s fell 40 → 34.29. The corresponding
cold comparison improved or held steady. P95 and p99 25 ms.
C4 covered missing C1 late history per PISSUE-054. Do not pool the
arms. Short windows, changing guest progress and CPU scheduling
remain confounders. Compare longer interleaved runs and attribute
missed latches before claiming better pacing.

### PISSUE-065 · EXP-038 follow-up · IN PROGRESS

Both offscreen sweeps repeated variability in an unchanged draw stage.
See [EXP-038](experiments/EXP-038.md) for all adverse cases in the
final sweep. Alternate the conversion methods within one process
to reduce placement and clock drift. The paired CPU test has three
consistent runs. Full Vulkan wall-time attribution remains open.

## PISSUE-071 · DEFERRED · Medium · Guest returned to Explorer during timing pass

Reproduce on S9 with EXP-038 timings/cache.apk and matching layout,
persistence off, Explorer slot 2. Wait at least 20 seconds without
input. Expected continued instructor flight. On TCc3, FEX and the
Android process stayed alive, but the game returned to the folder
window at about 18 seconds. The 23-poll recording ended at 16 s.
TCc3/after.log shows the switch from 1280×1024×16 to ×32 at
19:18:46.706 before the first exit tap at 19:18:50.707 and before
the scripted Escape. The tap landed in Explorer. No fault in the
Neo98 tag. Cause unknown. The timing window 5–9 s is complete.
Do not count this as a completed long replay. Check Android logs and
repeat beyond the transition on plain and diagnostic APKs.

## PISSUE-072 · PASSED · Low · Local switchback path

During EXP-038 the first local Sc deploy command tried exp38/UI
instead of exp36/UI. Its general experiment directory substitution
also changed the control path. adb failed to stat the APK before
installation. Expected the original EXP-037 binary. Selected exp36/UI
explicitly, compared the installed APK digest and layout bytes to those
original artifacts and verified desktop FEX and Adreno in Sc-boot.log.
No code change or replay exclusion. The helper is session-local.

### PISSUE-069 · EXP-038 · IN PROGRESS

The 6–9 s layer low fell 40 → 30 in the first batch and held at
40 in both reverse batches. Six-run medians 40 → 37.14. Small sample
tail and 2.4% more logical draws/frame. Monitor both pooled and
per-run intervals. No confirmed reason for the extra missed latches.

### PISSUE-071 · Follow-up · DEFERRED

TCc3/all.log from Android main and crash buffers contained no fatal
diagnostic or guest exit code. FEX invalidations rose from zero to
129 at the mode change, consistent with unloading but inconclusive.
Three fresh 35-poll repeats with the same diagnostic APK and layout
(Long1–3) each logged 26 consecutive 1280×1024×16 samples. All
six plain candidate replays also stayed in game. Cannot reproduce
on demand. If it recurs, capture guest process termination code
and exception history around 17–19 s before attributing to rendering.

### PISSUE-073 · Budget benchmark timed first-use translations · Medium · PASSED

EXP-039 originally ran 64 iterations before measuring a 1,024-iteration
sequence with a callback every 256 blocks. Expected zero new translations
when warm. The unmodified S9 control compiled another 330 inline blocks
and 323 then 7 in the calls case. Resumption enters additional addresses
inside the original multiblock. See exp39/R52W709D4EJ/A-budget-0.txt.
Rejected this pilot. Prime the full budget schedule three times and
report each primer separately. All timed warm samples in run2-* had
zero new translations and zero compile time across six pairs per device.

### PISSUE-054 · EXP-039 coverage update

A1 has nonoverlapping SurfaceFlinger history in the later segment.
Keep the complete 5–9 and 6–9 s windows. Exclude 14–16 and 4–19 s
from this run and require replacement coverage before comparison.

### PISSUE-069 · EXP-039 · IN PROGRESS

The six-run flyby layer low increased to 37.14 from 34.29, but the
combined 4–19 s low slipped from 37.86 to 36.62. Gaps over 26 ms
increased from 10/5,191 to 14/5,201 in that longer window. No confirmed
change in missed latches attributable to FEX. P95/P99 stayed at 25 ms.
The late coverage loss in A1 was replaced by A7 per PISSUE-054.

## PISSUE-074 · Medium · PASSED for descriptor changes · Remaining blend pipeline switches

Replay slot 2 at 1280×1024 with light maps and count actual pipeline
binds per download with timings and texture trace. Expect independent
fans to share runs. EXP-032 still saw 296 changes/read with two stages.
Overlap, binding differences and run capacity are possible causes.
Excess command traffic can slow busy scenes. Preserve overlapping order
and multi-stage topology. See [EXP-040](experiments/EXP-040.md).

The previous implementation ended the deferred run on every descriptor
difference even for multi-stage fans that retain distinct draw calls.
The new per-fan sets keep the existing overlap guards. Actual switches
fell from 263 to 246 per read in three S9 traces per build. Alternating
two maps in renderer_bench.py --fan-sets cut Vulkan commands from 360
to 264 at identical output. Overlap remains the dominant barrier.

### PISSUE-069 · EXP-040 · IN PROGRESS

See the [plain switchback](BENCHMARKS.md#exp-040--vulkan-fan-descriptors).
Median short layer low went from 40.00 to 37.14. With ~160 intervals
per run, the worst two determine a run's 1% low. Two controls and
three candidates fell below 35. Gaps over 26 ms rose from 2/962 to
3/969 at 6–9 s and 4/5203 to 8/5225 at 4–19 s. The absolute counts
are small and workloads differ. No established causal link. Keep
checking missed latches independently of draw and FPS improvements.

### PISSUE-070 · EXP-040 follow-up · PASSED

The temporary deployment check repeated the status=0 assumption on A6.
end-26900.log recorded Idle (1), session ended flags=1 code=0 and no
error. Verified no remaining process and unchanged protected files.
Corrected the local check to use the session end code and PID.

## PISSUE-075 · Medium · PASSED · Missing Machine power actions

On 234b344, open Machine in the private save-state build. Restart,
safe-mode restart and Windows shutdown should match the ordinary APK.
They disappear once slotTimes is populated, and the worker rejects boot
requests. The existing pending settings action therefore cannot restart.
Removed both private-build restrictions while keeping drive validation.
Explicit restarts take priority over automatic replay. On the S9, the
Safe Mode notice appeared, normal restart restored 1280×1024 and guest
shutdown returned code 0. See [EXP-041](experiments/EXP-041.md).

## PISSUE-076 · Low · PASSED · Patch preparation

The first EXP-041 dependency run failed to apply three insert-only hunks
of 0020 with only trailing context on macOS. See exp41/deps.log.
Give the patch exact replaced lines. Repeated dependencies.py from
the pinned sources with no rejects, exp41/deps2.log. The plain APK passed layout checks
and both exit modes passed the S9 budget and fault tests in EXP-041.

## PISSUE-077 · Low · PASSED · Minimal Linux test environment

Run the EXP-042 common suite in a minimal Ubuntu image with clang and
a JDK but no zlib development files. The state slot test should compile.
It failed because host_savestate.h includes zlib.h. Reproduced in the
local ARM64 container. Installed zlib1g-dev as in CI and documented it.
The full common suite then passed on both Linux architectures.
