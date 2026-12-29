# Engineering tasks

**Active scope after PERF-030.** Use light maps on for all StarLancer
tests. Benchmark Explorer slot 2 only. Slot 9 and all Lmaps=0 runs
are DEFERRED until requested again. Preserve existing evidence.

| ID | Status | Work and evidence |
| --- | --- | --- |
| PERF-001 | PASSED | P0 [device baseline](BASELINE.md) and [collector](PROFILING.md) |
| PERF-002 | IN PROGRESS | P1 [native audit](research/BUILD.md) and build comparisons |
| PERF-003 | IN PROGRESS | P2 frame attribution and overhead |
| PERF-004 | IN PROGRESS | P3 color ownership and presentation |
| PERF-005 | IN PROGRESS | P4 draw and state costs |
| PERF-006 | IN PROGRESS | P5 guest and JIT |
| PERF-007 | IN PROGRESS | P6 scheduling and warm stability |
| PERF-008 | TODO | Five minutes of combat, extended thermal run and compatibility gates |

Each experiment links its revision, files, hypothesis, method, result,
compatibility evidence, residual risk and next action.

## PERF-001 · P0 capture matrix · PASSED

c03de55 with external Python instrumentation. [Protocol](PROFILING.md)
and [device table](reports/COMBAT.md). All four modes have three 30 s intervals each. Same Direct3D installation. Captured controls and HUD
with FEX and Vulkan. See PISSUE-002 for variability. Next, replay under the stage counters. No A/B gain claimed.

## PERF-009 · Synthetic controls · PASSED

[EXP-003](experiments/EXP-003.md) meets the first deterministic native
fixture gate on the S9. See EXP-004b for the calibrated blend mix, indexing and texture groups. This native timing excludes x86.

## PERF-002 · IN PROGRESS

Control c03de55. Native C++ flags explained in [audit](research/BUILD.md).
Verified offline Debug and Profile, plus Release with the missing lint
dependency cached. Profile alone uses debug keys, FULL metadata, NDEBUG
and force-retained local frames. Against baseline expect no major change
from optimization level. Three profile controls ran on hardware. Release
was build-tested only. New files are in platform/android. Release entry
points keep their normal signing rules.

## PERF-003 · IN PROGRESS

Files in platform/android supply the profile switch and symbol artifacts.
The renderer and shared HAL instrumented builds compiled with Werror on JNI.
On the S9, 3×24 timestamped cases showed large conversion cost (EXP-004).
See EXP-004 for live texture pressure. Verification included
host syntax checks for the shared HAL and DDraw driver. Linux Vulkan host
tests skipped by their platform guard on Darwin.

## PERF-004 · IN PROGRESS

RGB565 and presenter variants are archived. See the CPU read attribution
experiment before considering changes in surface ownership.

### PERF-003 · T1280-A · PASSED stage capture

See [interval attribution and calibration](experiments/EXP-004.md).
Rechecked native timestamps on retail hardware and verified the timed
APK, guest registration and startup preferences. Symbols and native timing
cost calibration are both private. Overall P2 remains open for exclusivity,
guest/GPU overlap and layer correlation. Calibrated renderer_bench.cpp and
renderer_bench.py after sampling the guest.

## PERF-004 · EXP-005 · Attribution

Timing capture identifies the readback staging, CPU conversion, staging
preservation and presenter cost. See [RGB565 comparison](experiments/EXP-005.md).
The first standalone process loaded a stale library. The flight series uses
the verified APK directly. Control, renderer candidates and S9 inputs in
build/android/perf. Include cold and restarted cockpit samples separately.

## PERF-004 · EXP-006 · DEFERRED

[Presenter column map](experiments/EXP-006.md) compiles in the symbolized
APK. A point-sampling CPU benchmark on the actual device reproduced the
cost of repeated integer divisions. F→S at fixed 1280×1024 decreased second-thread
CPU demand with a small guest throughput loss. Wait for a standalone retest.
RSS and variance appear in [flight data](reports/FLIGHT.md). No PSS capture.

## PERF-005 · IN PROGRESS

[Command pressure and output checks](reports/RENDERER.md). Verified the
fixture against the real submission path and collected synthetic timings on
the tablet. Trace includes representative sets, pipelines, small draws, blend
and overlay volume. Per-pixel overdraw and shader blend coverage still need a
reference capture. Check repeated Vulkan state binds before changing command
generation. Avoid fixed-size material assumptions. DDraw and Vulkan instrumentation is compiled out of current controls.

### PERF-004 · EXP-005 · FAILED performance gate

ARM64 exactness passed. [Mixed case checksums](reports/RENDERER.md)
match across 48 cells. Three C and three F flight segments tied within
scatter. Reverted the specialized code and fast-path-specific test in
the product. Preserve the patch privately to reproduce the experiment.

## PERF-005 · EXP-007 · DEFERRED

[Redundant binds](experiments/EXP-007.md) on eeec037 plus EXP-006.
All offscreen outputs matched across 144 cases. Speed threshold failed
on both typical small and small heavy geometry. Candidate reverted.
Revisit on controlled driver clocks if bind cost becomes dominant.

## PERF-004 · EXP-008 and EXP-009 · IN PROGRESS

[Color readback source](experiments/EXP-008.md) PASSED one trace with
an actual read per writable lock. [Synthetic ownership](experiments/EXP-009.md)
PASSED with 144 output checks on the physical tablet. Compare CPU texture
restoration changes at constant writable permissions. No Vulkan surface
synchronization change in the shipping backend.

## PERF-004 · EXP-010 · FAILED gain gate

[Restoration mask](experiments/EXP-010.md) preserved fixture signatures but
missed the ≥1 ms threshold on all six high-resolution cases. Tested S9
via 3×24 per arm, tools/host_vulkan.cpp reverted. Inspect CPU edits and
decode time next. Compatibility of the candidate outside the fixture remains
untested.

## PERF-007 · IN PROGRESS

Control thermal status 0. [Flight table](reports/FLIGHT.md) includes the
second-thread tradeoff F→S. No sustained warmed claim. Need CPU/GPU frequency
alignment and audio continuity during higher command density.

## PERF-001 · EXP-011 · PASSED comparison

[Fixed intro](experiments/EXP-011.md). Matched Debug builds, three
55 s windows per build. Lower median on the performance branch. Use the same
window for a single-optimization retest. See platform/android/intro_summary.py.

## PERF-004 / PERF-006 · e451996 controls

[EXP-012](experiments/EXP-012.md) measures full-target overwrite after
writable locking. Adreno 740 and emulator renderer suites PASSED.
[EXP-013](experiments/EXP-013.md) isolates the FEX polling interval on
top of that variant. Keep the 47 s samples separate from combat.

## PERF-001 / PERF-003 · PASSED 47 s reporting

90f6d8c. Drop the low-activity tail for paired averages and 1% lows.
Replayed the same six IA-A/IA-B windows at 47 s, reproduced EXP-011
with --seconds 55 and verified legacy combat analysis on R1280-A.
platform/android/test_intro_summary.py verifies boundaries, duplicates,
tail exclusion and missing histories. See BENCHMARKS.md for results.

## PERF-004 · PASSED EXP-012 intro and synthetic gates

[Stage comparison](research/PIPELINE.md). Matched 556 draws/frame on
the timed builds. Independent layer and guest gains. Full clears can
skip the reload. Verify presentation and later combat before release.

## PERF-006 · FAILED EXP-013 gain gate

Reverted FEX scheduling experiment. [Evidence](experiments/EXP-013.md).
Next investigate PISSUE-018 and exclusive execution costs.

## PERF-010 · PASSED · [Native DirectX](native-directx/README.md)

EXP-014 starts from d367c4a after EXP-012 and the EXP-013 revert. Attribute
guest CPU separately from nested host work before designing a bridge.

* PASSED · EXP-014 CPU attribution and interface audit. [Results](native-directx/BENCHMARKS.md).
* PASSED · EXP-015 [shared HAL staging](experiments/EXP-015.md). Three timed and three untimed S9 runs, matched synthetic and emulator controls. Verify PISSUE-018 separately.
* PASSED · EXP-016 [x86 SDK feasibility control](native-directx/CONTROL.md) on S9 and AVD. Shared D24S8 fix. HAL pixel parity FAILED. Native COM bridge DEFERRED for lack of measured benefit.

## PERF-011 · PASSED for scheduler and overlay · EXP-017 desktop performance

Parent 20328b1. Reproduce the user's sub-50 overlay reading and compare
desktop with direct launch on the S9. Validate scheduler and session
counter behavior through game start, exit and subsequent launch.
PISSUE-029, PISSUE-030, PISSUE-031.

[EXP-017 evidence](experiments/EXP-017.md). Improved shell launch in
three S9 trials and restored DX counting. Low FPS stayed near 22.
Desktop launch remains a separate release test from direct launch.

## PERF-012 · PASSED · EXP-018 deadline-aware idle wait

Parent 01b820f. Test whether capping a host idle sleep to the next
PaceFrame deadline restores guest cadence after launching via Explorer.
Compare child17 and deadline18, both with child reporting enabled.

[EXP-018 results](experiments/EXP-018.md). Three fresh launches on S9,
three normal returns to Windows. Nine tests and three Android builds.
Next correlate unique guest events with SurfaceFlinger and test combat.

## PERF-013 · PASSED for renderer throughput · Dense combat

Parent 4cffa3f. [EXP-019](experiments/EXP-019.md) separates guest
workload, emitted commands and Android frame delivery at 1280×1024.
First collect a timed S9 control, then test one isolated change.

PERF-013 calibration PASSED. Parent 4cffa3f. Three Explorer launches,
C19a–c, sustained 46.52–48.22 guest updates/s in the busy band at
1,317–1,337 incoming calls. Added topology, paired synthetic comparison
and workload selection. Eleven Python checks pass. EXP-019 reports
the failed restart candidate and multi-stage guard. Validate the final
guard on S9 before selecting runtime changes.

PERF-013 · PASSED for renderer throughput. 8bf640d plus the
[guarded implementation](experiments/EXP-019.md), [results](reports/DENSE.md).
Measured 47.61→55.14 guest/s
in the busy band, with changed posts 47.61→45.64. Follow PISSUE-018.

## PERF-014 · PASSED for delivery · Exclusive display polling

cf27468, PISSUE-018. [EXP-020](experiments/EXP-020.md) tests whether
a completed exclusive update can reach the presenter sooner. Compare
against G19abc by application workload. Gate on serial changes and
frame pacing, not just completed Paint calls.

EXP-020 · FAILED busy pacing. P20abc median full changed rate 57.40/s,
but dense P95 worsened and same-serial post ratio rose. See EXP-020
for the supplemental P20d. EXP-021 · IN PROGRESS, bounded poll window.

PERF-014 · PASSED for delivery on cf27468 plus platform/android/guest.cpp.
[EXP-021](experiments/EXP-021.md) gives methodology, numbers, trade-offs
and artifacts. S9 desktop verified in normal Debug after three timed
rounds. Revisit PISSUE-018, PISSUE-034 and PISSUE-038. Live results
are mixed manual and automated. Do not mark final acceptance passed.

PERF-015 · IN PROGRESS on f1e33c3. [EXP-022](experiments/EXP-022.md)
isolates fill, overlap and alpha at fixed dense workload. Compare
presentation scaling separately. Keep manual S9 sessions undisturbed.

PERF-015 · PASSED for synthetic coverage in EXP-022. Timed and
ordinary S9 plus ordinary emulator. PISSUE-038 remains open.

PERF-016 · IN PROGRESS at 711e3a5. EXP-023 measure a vectorized
nearest scaler against current Scale and EXP-006 in the same process.

PERF-016 · PASSED for the presenter. [EXP-023](experiments/EXP-023.md)
verified in RAM, ANativeWindow and six FEX/Vulkan demo launches on S9.
PISSUE-040 needs heavier replay before any game FPS conclusion.

PERF-017 · IN PROGRESS at 22a8864. [EXP-024](experiments/EXP-024.md)
Windows machine save-state support for repeatable flight sequences.

PERF-017 · PASSED for opt-in replay. EXP-024 documents the changes,
before/after, two AVD restores, two S9 restores and limitations.
Ordinary Debug, Profile and Release still build without probe code.
PERF-018 · TODO. Establish workload repeatability from the user's
specific slow encounter and quantify diagnostic overhead. PISSUE-040
remains open. Production state management is DEFERRED.

PERF-018 · IN PROGRESS at 75c56ce. EXP-025. User marked
a ten-second sequence with several drops. Verify two quick-state
hashes in place before/after. Replay the latest (14:17:51) with
no input. Measure 1–11 and 5–10 s from the rebuilt process, then
collect matched timing data. No state archives in Git.

PERF-019 · IN PROGRESS. EXP-026 test RGB555 dither on the
verified masks. Require identical pixels, at least 1 ms/frame less
conversion, and three uninstrumented S9 replays versus A.

PERF-018 · PASSED for the repeatable 5–10 s load increase and
diagnostic controls. Work varies slightly across replays. See EXP-025.
PISSUE-040 reproduced high conversion time. Frequency causality open.

PERF-019 · PASSED for measured RGB555 conversion and S9 replay.
Parent ca3b8c4. [EXP-026](experiments/EXP-026.md) includes controls,
timings, switchback, 18 Android tests, native tests and remaining risk.
PERF-020 · TODO. Profile GPU execution versus waits and CPU draw
state changes before choosing a further optimization.

PERF-021 · PASSED for diagnosis at 7da38eb. [EXP-027](experiments/EXP-027.md)
traced three restores and isolated the Light Maps setting on cold
starts. S9 uses two-stage ADD. Three cold runs per setting showed
no intro improvement from disabling light maps. Both saves checked.
Optimized build and private configuration restored. Continue PERF-020.

PERF-022 · PASSED at 2f45c19 plus [EXP-028](experiments/EXP-028.md).
Ten private Windows slots, exact restart selection, restored D/E
mounts. AVD overwrite and non-latest load passed after media changes.
S9 cold launch with private Lmaps=0 and 1280×1024 INI. All five
quick saves preserved. Instructor comparison awaits a new capture.

PERF-023 · PASSED at c3e46fc. [EXP-029](experiments/EXP-029.md) slot 10 backup.
Verified backup SHA-256, machine stream, metadata and journal.
Pair slot 1 (Lmaps=1) and slot 10 (Lmaps=0), both 1280×1024.
Pilot guest logs show offset camera timing.

PERF-024 · PASSED for comparison on media28, target unmet.
[EXP-029](experiments/EXP-029.md) covers all six measured replays,
two visual checks, TA/TB trace pair, PISSUE-058 and slot 10 restore.
Next PERF-020 focus on additive draws in the second dip.

PERF-025 · PASSED for particle throughput. [EXP-030](experiments/EXP-030.md)
at 106cb6a plus shared Vulkan strip batching. 31.94 → 53.39 and
34.35 → 56.49 guest/s at 14–16 s. Three replays per slot per build.
Paired synthetic images, S9 and AVD Vulkan tests, visual checks,
19 summary tests and save checks passed. PISSUE-059/060 resolved.
PERF-020 remains open for the 5–9 s dip and sustained combat.

PERF-026 · PASSED for diagnosis at 9ebdd32. EXP-031. Separate projected fill, state switching and guest work at 5–9 s in the instructor saves.

PERF-027 · PASSED for flyby improvement at 026046c plus EXP-032.
Dual-stage binding reuse across disjoint fans. Three replays per slot,
44.31 → 49.54 guest/s on slot 1, 48.80 → 49.79 on slot 10. S9 and
AVD tests and APK builds in [EXP-032](experiments/EXP-032.md).
PISSUE-061 remains below target. PISSUE-065 needs isolated profiling.

PERF-028 · PASSED for measurement · [EXP-033](experiments/EXP-033.md).
221fc2a merged upstream. Build, layout guards and S9 cold desktop boot
PASSED. Three verified Explorer replays per slot. 48.32 on and
53.54 off guest/s at 5–9 s. Target FAILED. Continue PISSUE-061.

PERF-029 · PASSED for attribution · [EXP-034](experiments/EXP-034.md).
Branch android-perf-fex-jit at 919f0cc. Establish FEX compilation
cost from the global totals. Tune only with slot 2. Verify both
Explorer saves against the same-build control before retaining a change.

EXP-034 completed on the S9. Rejected 64, retained 300. Three runs
per cap per slot. PISSUE-066 PASSED, PISSUE-067 DEFERRED. The
next proposed branch is Vulkan preparation after user review.

PERF-029 follow-up at e328f82 · PASSED for the
[compilation savings analysis](experiments/EXP-034.md#compilation-savings).
Rechecked 12 Explorer captures and six S9 synthetic trials. The 64
limit reduced total replay compilation by 24.9–26.9% and increased
synthetic cold compilation by 42.1–92.7%. Adaptive sizing DEFERRED.

## PERF-030 · PASSED · Vulkan pipeline cache persistence

[EXP-035](experiments/EXP-035.md) from 5576626, code 1da1037.
Keep Android private driver data across processes. Three S9 pairs per
slot. First-report creation 99.70 → 3.34 ms on 2 and 82.89 → 2.42 ms
on 9. Synthetic output matched within each device across all pairs. See
[BENCHMARKS](BENCHMARKS.md) for early gaps, steady FPS and layer lows.
PISSUE-068 fixed and covered. PISSUE-061 remains open. Next isolate
switches between existing pipelines in a separate branch after review.

## PERF-031 · PASSED · Vulkan draw preparation

[EXP-036](experiments/EXP-036.md) from f98ed16. Compare actual
state emissions, CPU recording time, GPU time and S9 replays with
the driver cache primed. Only Explorer slot 2, Lmaps=1.

PERF-031 · PASSED at b84b886. Command suppression reduced actual
binding calls in the 6–9 s flyby by 63% in the timed replay. Three
plain S9 runs each, guest/s 48.55 → 52.06. Layer 1% lows varied by
window. See PISSUE-069. Screenshots v36b2_6 and v36b2_14 showed
ships, nebula and debris. The 60 FPS gate remains open.

## PERF-032 · PASSED · Descriptor key storage

[EXP-037](experiments/EXP-037.md). Measure an isolated storage change
above b84b886 on the same roadmap branch. Repeat the final comparison
with persistence disabled against the original f98ed16 control.

PERF-032 verified. Three matched synthetic pairs on S9 with identical
output and roughly half the BindTextures time. The combined 6–9 s
guest rate increased 48.48 → 51.52 with no file loaded. No new
pipelines there. Layer low remained 40. Adreno and emulator Vulkan
tests passed. The warm combined window pacing risk remains open.

## PERF-033 · PASSED · Android Video cache control

[EXP-037](experiments/EXP-037.md) on renderer 483245a. Expose a
default-on preference in MachinePanel and MachineActivity to test
persistence without a diagnostic file. Three fresh slot 2 loads with
the setting off read zero bytes. Pause saved zero and the old digest
matched. Turning it back on loaded 68,432 bytes. First report creation
98.76 ms off versus 3.43 ms warm. No separate UI throughput claim.
Documented restart timing in platform/android/README.md. Android can
evict the file. Stop for review.

## PERF-034 · PASSED · Vulkan framebuffer readback

Step 3 from f46087d. [EXP-038](experiments/EXP-038.md) compares
CPU conversion and full-color retention on S9 with persistence off.

PERF-034 passes the conversion gate. tools/host_surface_pixels.h
and tools/host_vulkan.cpp now populate both retained images during
RGB555 conversion. S9 6–9 s 1.555 → 1.016 ms in timing builds.
Six ordinary runs per arm 52.27 → 52.53 guest/s. Layer low 40 →
37.14. Small rate improvement and mixed pacing. Keep the CPU saving.
No 60 FPS claim. Vulkan and pixel checks passed on S9 and emulator.
See PISSUE-069 and PISSUE-071. Stop after step 3 for review.

## PERF-035 · PASSED · Installer integration

Merge ac0dea6 brought the ISO installer into e46d75f. Check whether
packaging or the A63/A64 corrections changed the measured runtime.
Compare final/state/cache.apk under build/android/perf/merge3448341/
against build/android/perf/state25/exp38/final/cache.apk. Packaged
libneo98.so, unstripped library and cache.layout each matched their
step 3 counterpart byte for byte. There were zero unresolved layout
rules. No new FPS measurement or performance claim. The installer
and Java UI changed. See [integration checks](../execution/TRACKER.md#android-installer-and-performance-integration)
for coverage and limits. Next verify the updated APK on the S9 before
collecting new timing data.

## PERF-036 · PASSED for warm execution · Warm FEX execution

Roadmap 4 on android-perf-fex-execution from 0295642. [EXP-039](experiments/EXP-039.md)
uses private Explorer slot 2, light maps on and pipeline persistence off.
Separate generated guest PCs and dispatcher PCs from JIT compilation and host work.
Preserve scheduling precision and compare ordinary builds for FPS.

Instrumentation 86b32a6 and shared FEX patch 0019. [Measurements](BENCHMARKS.md#exp-039--fex-block-exits).
Both S9 six-pair batches improved every warm budgeted pair. The AVD
corroborated the direction. 34 Android host tests and 13 Mac CPU
scripts passed. Cold and invalidated cases mixed. Six S9 restores per
build and interval showed 52.29 → 52.53 guest FPS at 6–9 s. The sign
changed across batches. PISSUE-073 resolved. PISSUE-069 remains open.
Stop for review. No sustained-combat claim.

## PERF-037 · PASSED for descriptor changes · Vulkan pipeline switching

Step 7 on android-perf-vulkan-batching, b82e630 → 80d95af. See
[EXP-040](experiments/EXP-040.md) for implementation, fixture, checks
and risks and [benchmark table](BENCHMARKS.md#exp-040--vulkan-fan-descriptors).
S9 switches fell 6.4% in traces. S9 and AVD exact references passed.
Six plain restores per arm. No confirmed game gain. Track PISSUE-069.
Stop for branch review before new work.

## PERF-038 · PASSED · System settings

From 234b344 on android-perf-system-settings. Verified 18 settings in both states on the S9, including 15 new choices. Restored Machine restart, safe mode and shutdown in the private build. All 11 Vulkan configurations passed on the emulator and S9. [EXP-041](experiments/EXP-041.md).

## PERF-039 · PASSED · Synthetic CI

From 948f16d. Replace private replay as a requirement for System
regressions with generated inputs, reference checks and native workloads
on the existing Linux and macOS runners. See [EXP-042](experiments/EXP-042.md).
