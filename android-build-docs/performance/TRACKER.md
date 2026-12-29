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

## PERF-001 · P0 · IN PROGRESS

c03de55 with external Python instrumentation. [Protocol](PROFILING.md)
and [device table](reports/COMBAT.md). 1280×1024 and 1024×768 have three
30 s intervals each. Same Direct3D installation. Captured controls and HUD
with FEX and Vulkan. See PISSUE-002 for variability. Next, lower resolutions
and deterministic renderer fixture. No A/B gain claimed.

## PERF-009 · Synthetic controls · PASSED

[EXP-003](experiments/EXP-003.md) meets the first deterministic native
fixture gate on the S9. Recalibrate material mix and switch frequency when
the sampled renderer trace is ready. This native timing excludes x86.
