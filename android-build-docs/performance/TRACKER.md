# Engineering tasks

| ID | Status | Work and evidence |
| --- | --- | --- |
| PERF-001 | IN PROGRESS | P0 [device baseline](BASELINE.md) and [collector](PROFILING.md) |
| PERF-002 | IN PROGRESS | P1 [native audit](research/BUILD.md) and build comparisons |
| PERF-003 | IN PROGRESS | P2 frame attribution and overhead |
| PERF-004 | TODO | P3 color ownership and presentation |
| PERF-005 | TODO | P4 draw and state costs |
| PERF-006 | TODO | P5 guest and JIT |
| PERF-007 | TODO | P6 scheduling and warm stability |
| PERF-008 | TODO | Five minutes of combat, extended thermal run and compatibility gates |

Each experiment links its revision, files, hypothesis, method, result,
compatibility evidence, residual risk and next action.

## PERF-001 · P0 capture matrix · PASSED

c03de55 with external Python instrumentation. [Protocol](PROFILING.md)
and [device table](reports/COMBAT.md). All four modes have three 30 s intervals each. Same Direct3D installation. Captured controls and HUD
with FEX and Vulkan. See PISSUE-002 for variability. Next, replay under the stage counters. No A/B gain claimed.

## PERF-009 · Synthetic controls · PASSED

[EXP-003](experiments/EXP-003.md) meets the first deterministic native
fixture gate on the S9. Recalibrate material mix and switch frequency when
the sampled renderer trace is ready. This native timing excludes x86.

## PERF-002 · IN PROGRESS

Control c03de55. Native C++ flags explained in [audit](research/BUILD.md).
Verified offline Debug and Profile, plus Release with the missing lint
dependency cached. Profile alone uses debug keys, FULL metadata, NDEBUG
and force-retained local frames. Against baseline expect no major change
from optimization level. Need same-scene hardware A/B and independent
installation validation. New files are in platform/android. Release entry
points keep their normal signing rules.

## PERF-003 · IN PROGRESS

Files in platform/android supply the profile switch and symbol artifacts.
The renderer and shared HAL instrumented builds compiled with Werror on JNI.
On the S9, 3×24 timestamped cases showed large conversion cost (EXP-004).
Validate the path and texture envelope on live combat. Verification included
host syntax checks for the shared HAL and DDraw driver. Linux Vulkan host
tests skipped by their platform guard on Darwin.

## PERF-004 · IN PROGRESS

The color conversion inside DownloadColor is a measured candidate. Isolate
RGB565 dither first. Check each sample and pixel, pitched rows and guard
bytes. Reject a fast path if it changes the guest's output. No downloads
will be invalidated before the CPU read contract is resolved.
