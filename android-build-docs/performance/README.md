# Android performance

[Work order](PLAN.md) · [Tracker](TRACKER.md) · [Issues](ISSUES.md) · [Handoff](HANDOFF.md)

[Baseline](BASELINE.md) · [Capture protocol](PROFILING.md) · [Results](BENCHMARKS.md) · [Optimization decisions](OPTIMIZATIONS.md)

Keep APKs, traces, full device logs and guest captures under ignored `build/android/perf/`.
Use the S9 Ultra. Guest installation, C.registry and settings are private.
Commit only procedures, analysis and aggregate data.

## Optimization roadmap

Step 4 merged locally into android-perf-intro at b82e630. Step 7
is on android-perf-vulkan-batching. Stop for review after this branch.
Steps 1–6 keep the earlier branch numbers. Potential is a hypothesis
unless measured.

| # | Focus | Status | Evidence and remaining opportunity |
|---|---|---|---|
| 1 | FEX JIT compilation and block size | PASSED for investigation | [EXP-034](experiments/EXP-034.md) · 64 saved 24.9% of replay compilation time but lost on cold synthetic tests and gave no flyby gain. Keep 300. Low sustained potential. |
| 2 | Vulkan draw preparation and bindings | PASSED | [EXP-036](experiments/EXP-036.md) and [EXP-037](experiments/EXP-037.md) · 63% fewer binding calls in the timed replay. Combined changes raised warm guest FPS from 48.55 to 52.40 and persistence-off FPS from 48.48 to 51.52. |
| 3 | GPU readback and framebuffer synchronization | PASSED for conversion, IN PROGRESS for synchronization | [EXP-038](experiments/EXP-038.md) · Conversion and retention fell from 1.555 to 1.016 ms. The roughly 4 ms wait overlaps GPU work. Preserve writable locks and measure how much can be hidden. |
| 4 | FEX translated-code execution | PASSED for warm CPU workloads | [EXP-039](experiments/EXP-039.md) · Out-of-line budget exits reduced warm S9 CPU test times by 33–41% across two batches at a 256-block budget. The game difference was inconclusive. |
| 5 | Persistent Vulkan pipeline cache | PASSED | [EXP-035](experiments/EXP-035.md) and [Video control](experiments/EXP-037.md) · Repeat-launch pipeline creation in the first report fell from 99.70 to 3.34 ms. No creations during the 6–9 s dip. |
| 6 | Persistent FEX translations and AOT | DEFERRED | [Adapter audit](research/FEX.md) · Mainly a startup candidate. Guest memory access, relocation and invalidation need validation before a trial. |
| 7 | Vulkan pipeline switching and advanced batching | IN PROGRESS | [Guarded batching](experiments/EXP-019.md), [strip joins](experiments/EXP-030.md) and [disjoint fans](experiments/EXP-032.md) landed. Measure remaining real switches and compatible runs before expanding batching. Preserve order and blending. |
| 8 | Asynchronous rendering and CPU/GPU overlap | TODO | [Lock evidence](reports/LOCKS.md) · Potentially high, with substantial correctness risk. Identify independent work before the required guest read. Shares the same wait as step 3. |
| 9 | Android scheduling and frame pacing | IN PROGRESS | [Bounded polling](experiments/EXP-021.md) landed. Investigate missed latches and inconsistent 1% lows in [PISSUE-069](ISSUES.md). High priority for smoothness. |
| 10 | Native DirectX runtime replacement | DEFERRED | [Intro CPU samples](native-directx/BENCHMARKS.md) attributed 0.23–0.28 ms/frame to translated DDRAW and D3DIM700. [SDK control](native-directx/CONTROL.md) gave no demonstrated advantage. Low priority. |

**Latest S9 comparison** · [EXP-039](BENCHMARKS.md#exp-039--fex-block-exits)
used six valid restores per build and interval, Explorer slot 2 at
1280×1024, light maps on, FEX 300 and persistence off. Flyby guest
FPS went from 52.29 to 52.53 at 6–9 s. Median layer 1% low went
from 34.29 to 37.14 FPS, but fell from 37.86 to 36.62 over 4–19 s.
Layer events can repeat. The 19.04 ms guest interval leaves about
2.37 ms to recover for 60 FPS. Separate experiments have different
controls and their gains cannot be added. Sustained combat and
thermal acceptance remain open.

## Experiment index

* [EXP-001 real combat](experiments/EXP-001.md) and [round data](reports/COMBAT.md)
* [EXP-003 synthetic fixture](experiments/EXP-003.md) and [native flags](research/BUILD.md)
* [Pipeline and ownership](research/PIPELINE.md) and [translation research](research/FEX.md)
* [Combat calibration](experiments/EXP-004.md), [fixture comparisons](reports/RENDERER.md) and [color experiment](experiments/EXP-005.md)
* [Combat A/B](reports/FLIGHT.md) and [sampling study](experiments/EXP-006.md)

* [State binding experiment](experiments/EXP-007.md) and [cell ranges](reports/BINDS.md)
* [Readback callers](experiments/EXP-008.md), [writable probe](experiments/EXP-009.md) and [timing table](reports/LOCKS.md)

* [Restore selection](experiments/EXP-010.md) and [paired timings](reports/LOCKS.md)

* [Instant Action introduction at 1280×1024](experiments/EXP-011.md)

* [Full color clears](experiments/EXP-012.md) and [FEX clock polling](experiments/EXP-013.md)

* [Native DirectX investigation](native-directx/README.md)

* [Selective HAL vertex staging](experiments/EXP-015.md)

* [SDK x86 control and depth validation](native-directx/CONTROL.md)

* [Explorer game scheduling and DX overlay](experiments/EXP-017.md)

* [Idle waits and guest frame deadlines](experiments/EXP-018.md)

* [Dense combat and small Vulkan draws](experiments/EXP-019.md)

* [Exclusive display polling](experiments/EXP-020.md)

* [Bounded polling after an exclusive update](experiments/EXP-021.md)

* [Controlled coverage and overlap](experiments/EXP-022.md)

* [ARM64 scaling and in-app comparison](experiments/EXP-023.md)

* [Windows machine replay on Android](experiments/EXP-024.md) · [Build and test](PROFILING.md#exp-024)

* [Reported frame drops and repeatable S9 profiling](experiments/EXP-025.md)

* [ARM64 RGB555 conversion and S9 switchback](experiments/EXP-026.md)

* [Hardware light maps and layered draws on S9](experiments/EXP-027.md)

* [Ten Windows state slots and private-session mounts](experiments/EXP-028.md)

* [Instructor sequence with light maps enabled and disabled](experiments/EXP-029.md)

* [Triangle strip batching and the explosion workload](experiments/EXP-030.md)

* [Flyby geometry and state changes](experiments/EXP-031.md)

* [Bounded batching across disjoint fans](experiments/EXP-032.md)

* [EXP-033 Explorer snapshot setup and upstream merge](experiments/EXP-033.md)

* [EXP-034 FEX translation size and compilation cost](experiments/EXP-034.md)

* [EXP-035 Vulkan pipeline cache persistence](experiments/EXP-035.md)

* [EXP-036 Vulkan command recording and draw state](experiments/EXP-036.md)

* [EXP-037 Descriptor preparation and the cache-disabled comparison](experiments/EXP-037.md)

* [EXP-038 Vulkan framebuffer conversion and retained colors](experiments/EXP-038.md)

* [EXP-039 FEX execution and block exits](experiments/EXP-039.md)

* [EXP-040 Vulkan descriptor changes within deferred fan runs](experiments/EXP-040.md)
