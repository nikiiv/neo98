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
