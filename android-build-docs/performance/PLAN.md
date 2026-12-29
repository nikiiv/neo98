# Performance acceptance

| Phase | Gate |
| --- | --- |
| P0 | Same S9 installation, Instant Action, fixed input and combat window. Three runs for each of 640×480, 800×600, 1024×768 and 1280×1024. |
| P1 | Audit generated flags and linked dependencies. Compare symbolized optimized and production builds with baseline before architecture changes. |
| P2 | Bound observer cost. Rank guest, host, GPU, queue and display delays with independent clocks. |
| P3 | Attribute downloads. Test residency or transfer changes against locks, flips, blits, GDI, screenshots, overlays and Linux fast paths. |
| P4 | Count commands and state changes. Preserve draw order, alpha, depth, formats and shading. |
| P5 | Compare FEX compile and steady execution, block and budget exits, linking, invalidations and cache behavior. Separate startup and AOT research. |
| P6 | Test overlap, core placement, pacing, audio, input and thermal stability with repeated rounds. |

1280×1024, 60 Hz target. Require ≥59 unique FPS, slowest 1% ≥50 FPS,
mean budget 16.67 ms, p95 ≤18 ms and p99 ≤25 ms. Accumulate at least
300 seconds of active combat and separately run longer warmed rounds.
Inspect HUD, weapons, audio, control response, stability, memory, exit
and relaunch. Check other guests, DirectX, Glide, DOS, desktop and input
on Android and shared desktop hosts. Keep untested platforms open.
One change per comparison. Reject regressions, duplicates, quality reductions
and game-specific runtime behavior.
