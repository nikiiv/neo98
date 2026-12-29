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
