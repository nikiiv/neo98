# EXP-001 · Combat on the unchanged APK

c03de55, debug, Vulkan, FEX, guest 60 Hz. Source for every row is
build/android/perf/<ID>/{raw,guest.log}. 30 s layer sample, counters
span the inner complete 1 s intervals. Check pre/end images separately.
DX counts guest presents. Layer counts actual SurfaceFlinger presentations.
1% is 1000 divided by mean of the largest ceil(N/100) intervals.
Long counts layer intervals above 16.77 ms including 25 ms cadence.
Neither deadline count nor refresh period implies a missing game image.

| ID | DX/s | Posts/s | Layer/s | Mean | p50 | p90 | p95 | p99 | 1% | Var ms² | Long | Draw/frame | Sync copies/frame | JIT/s |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| B1024-a | 59.55 | 59.00 | 58.98 | 16.95 | 16.67 | 16.67 | 25.00 | 25.00 | 30.42 | 12.28 | 152 | 565.2 | 1.000 | 19.87 |
| B1024-f | 59.64 | 59.29 | 59.33 | 16.85 | 16.67 | 16.67 | 25.00 | 25.00 | 32.24 | 11.29 | 136 | 564.6 | 1.000 | 2.37 |
| B1024-g | 59.51 | 59.16 | 59.17 | 16.90 | 16.67 | 16.67 | 25.00 | 25.00 | 32.24 | 11.93 | 150 | 564.8 | 1.000 | 3.16 |
| B1280-1 | 51.54 | 51.58 | 51.54 | 19.40 | 16.67 | 25.00 | 25.00 | 25.00 | 30.00 | 18.91 | 510 | 561.9 | 1.000 | 9.11 |
| B1280-2a | 47.06 | 47.95 | 47.96 | 20.85 | 16.67 | 25.00 | 25.00 | 41.67 | 23.08 | 32.14 | 659 | 816.2 | 0.999 | 3.62 |
| B1280-3b | 51.19 | 51.22 | 51.26 | 19.51 | 16.67 | 25.00 | 25.00 | 25.00 | 30.48 | 18.22 | 523 | 564.4 | 1.001 | 1.89 |
| B800-a | 60.00 | 60.00 | 60.00 | 16.67 | 16.67 | 16.67 | 16.67 | 16.67 | 45.00 | 0.93 | 12 | 555.1 | 1.000 | 27.45 |

CPU entries are the two busiest threads by tick delta per second (100 ticks/s).
GPU is the ratio of summed KGSL busy to total samples. Thermal is the system
status after capture. CPU frequencies are sampled medians in MHz by core.
RSS is peak sampled resident MiB. Low device-wide GPU utilization alone
does not measure time the guest spends waiting for the GPU.

| ID | Two busiest CPU % | GPU % | Thermal | Peak RSS | MHz |
| --- | --- | --- | --- | --- | --- |
| B1024-a | 81.5, 78.8 | 18.5 | 0 | 513.5 | 1123, 1123, 1123, 2803, 2803, 2803, 2803, 3360 |
| B1024-f | 81.8, 78.8 | 18.5 | 0 | 535.4 | 1018, 1018, 1018, 2803, 2803, 2803, 2803, 2227 |
| B1024-g | 81.5, 78.8 | 18.5 | 0 | 538.9 | 1402, 1402, 1402, 2803, 2803, 2803, 2803, 2227 |
| B1280-1 | 79.4, 72.9 | 18.1 | 0 | 559.6 | 1507, 1565, 1565, 2803, 2803, 2803, 2755, 3187 |
| B1280-2a | 78.6, 67.5 | 18.9 | 0 | 563.2 | 1018, 1018, 1018, 2707, 2707, 2707, 2707, 3187 |
| B1280-3b | 79.5, 73.9 | 18.1 | 0 | 564.8 | 1450, 1171, 1171, 2803, 2803, 2803, 2803, 3274 |
| B800-a | 82.6, 81.2 | 16.1 | 0 | 495.1 | 1344, 1344, 1344, 2803, 2803, 2803, 2803, 3360 |
