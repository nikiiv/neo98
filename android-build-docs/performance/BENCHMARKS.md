# Combat measurements

| Revision | Build | Mode | Runs | Guest/s | Posts/s | Layer/s | Unique/s | 1% low | p95 / p99 ms |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| historical | Stage 8 | 1024×768 | 1 | — | 54.71 | 54.71 | — | — | 25 / 41.67 |
| historical | A39 | 1280×1024 | 1 | — | 45.64 | 45.61 | — | — | 25 / 33.33 |

### EXP-001

[All comparable windows and distributions](reports/COMBAT.md).
Private APK and captures in build/android/perf. Examine the dispatch count
before comparing two averages. 1280 paints with 562 versus 816 calls differ
by more than 4 guest FPS within the same APK.

Control windows by screen mode, no heavy instrumentation inside these builds.
Each range uses three samples. See the [complete flight tables](reports/COMBAT.md).
Even at 800×600, 60 posts/s sometimes coincide with 25 ms intervals.

| Mode | Guest frames/s | Layer events/s | Layer p95, ms | Status |
| --- | --- | --- | --- | --- |
| 640×480 | 60 | 60 | 16.67–25 | PASSED capture |
| 800×600 | 60 | 59.97–60 | 16.67–25 | PASSED capture |
| 1024×768 | 59.51–59.64 | 58.98–59.33 | 25 | PASSED capture |
| 1280×1024 | 47.06–51.54 | 47.96–51.54 | 25 | FAILED target |

Keep repeated content and frames not reaching the device visible in the
accounting. A layer mean of 60 does not pass the unique-frame test.

## Profile series at 1280×1024

[Individual pilots and variance](reports/FLIGHT.md). Medians of three
cold launches. Parent eeec037. FPS overlay stays on.

| APK | Guest/s | Layer/s | 1% low | p95 ms | Gate |
| --- | --- | --- | --- | --- | --- |
| C profile | 52.06 | 52.21 | 32.54 | 25 | FAILED |
| F color | 52.11 | 52.23 | 32.54 | 25 | FAILED |
| S color + columns | 51.20 | 51.31 | 39.18 | 25 | FAILED |

T and R are single diagnostics. Layer timing includes visually repeated
frames. The timings for [fixed renderer loads](reports/RENDERER.md),
[bindings](reports/BINDS.md) and [writable synchronization](reports/LOCKS.md)
are independent of game progression. Never convert their reciprocal into
a combat FPS result.

The stock S9 debug baseline and matched profile have different draw
distributions. C controls include around 582 calls/frame, B includes an
816 case with higher fragment and command pressure. Group by scene.
EXP-009 and EXP-010 each verified 144 offscreen cell signatures. The
10th experiment missed the throughput gate and the code was removed.

## Instant Action intro only

[EXP-011](experiments/EXP-011.md) uses 55 s from the press at 1280×1024.
The control averaged 50.53 displayed FPS and the current build 49.56 FPS.
The three-launch medians were 50.98 and 49.29 respectively.
