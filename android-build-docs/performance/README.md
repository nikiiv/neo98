# Android performance

[Work order](PLAN.md) · [Tracker](TRACKER.md) · [Issues](ISSUES.md) · [Handoff](HANDOFF.md)

[Baseline](BASELINE.md) · [Capture protocol](PROFILING.md) · [Results](BENCHMARKS.md) · [Optimization decisions](OPTIMIZATIONS.md)

Keep APKs, traces, full device logs and guest captures under ignored `build/android/perf/`.
Use the S9 Ultra. Guest installation, C.registry and settings are private.
Commit only procedures, analysis and aggregate data.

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
