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
The control averaged 50.53 displayed FPS and the then-current build 49.56 FPS.
The three-launch medians were 50.98 and 49.29 respectively.

## First 47 seconds at 1280×1024 · supersedes the intro window above

Same S9 Ultra, 60 Hz guest with overlay, same press, no further input.
Exclude [47 s, 55 s) on *every* build. [EXP-012](experiments/EXP-012.md)
and [EXP-013](experiments/EXP-013.md). Three trials per row. Separate
the mean over 141 s from the median of three run averages. Low 1% is
the median of three per-run lows. Layer events can repeat content.

| Revision / change | Mean FPS | Median FPS | Low 1% FPS | Median guest/s | Median late intervals | P95 / P99 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| c03de55, IA-A2 to A4 | 49.74 | 49.85 | 24.20 | 48.82 | 39.3% | 25 / 33.33 |
| 0c4cc7a runtime, IA-B1 to B3 | 49.09 | 49.23 | 24.62 | 48.57 | 42.1% | 25 / 33.33 |
| e451996 + Vulkan, V12a–c | 58.56 | 58.57 | 26.88 | 58.71 | 8.5% | 25 / 33.33 |
| Vulkan + FEX polling trial, F13a–c | 58.63 | 58.51 | 26.88 | 58.79 | 7.9% | 25 / 33.33 |

Fresh IA-B binary check C12a yielded 49.51 average and 22.50 low.
Vulkan gained 9.34 FPS (19.0%) and 2.26 low (9.2%) over the median
IA-B control. Versus the pre-profiling IA-A, gains were 8.72 and 2.68.
The 47 s window keeps median draws per frame close at 548 / 556 / 550 /
557 respectively. Compare 520–568 in individual 55 s runs. Thermal
status 0 at all boundaries, first click 18.92–19.59 s post launch.
No claim of 59 unique FPS, latency compliance, active combat or warm
stability. Use the first 47 s for future intro comparisons.

A separate final guard verification (V12g) measured 58.30 FPS with
26.88 low and 58.35 guest/s. Do not mix in timed D12b and DV12g, which
saw 46.24→52.64 changed DirectDraw serials posted/s. See PISSUE-018.

## EXP-014 · [DirectX attribution](native-directx/BENCHMARKS.md)

Parent d367c4a. PC14a/b/c, 47 s intro median 58.51 layer/s, 28.47 low,
58.02 guest/s. DDRAW and D3DIM700 together ~0.265 ms/frame on CPU.
Measurements only. No optimization or unique-display claim.

## EXP-015 · [Selective staging](experiments/EXP-015.md)

f74b945 → candidate. S9 47 s intro medians of three, 1280×1024. Debug
layer 58.57→58.81, 1% low 26.88→27.10, guest 58.71→58.41. Separate
profiles DP2 1.913→1.608 ms. Retain the lower cost. No proven FPS gain.

## EXP-016 · [SDK demo control](native-directx/CONTROL.md)

7d7e200 plus diagnostic routing and packed-depth fix. S9 T&L HAL 60.00
guest/s for both x86 implementations. No observed FPS gain. Standard
HAL pixel comparison failed. Separate synthetic experiment only.

## EXP-017 · [Explorer launches](experiments/EXP-017.md)

20328b1 → child17. Three desktop intro medians 47.38→54.79 layer/s,
22.44→22.33 low, DX unavailable→55.26/s. Direct 20328b1 control
58.32/s, 25.45 low. Keep launch modes separate.

## EXP-018 · [Bound idle sleep by pending retrace](experiments/EXP-018.md)

01b820f → deadline18. Three 47 s desktop trials. Median layer
54.79→57.19, 1% low 22.33→25.92, DX 55.26→57.29. The user's original
20328b1 APK had 127/137 complete overlay samples below 50. Candidate
3/137. Independent of the single direct launch check.

## EXP-019 · [Guarded Vulkan batching](reports/DENSE.md)

4cffa3f + probes → stage19t (runtime on 8bf640d). S9 1280×1024,
Explorer, three timed 30 s combat windows per side. Medians.

| Scope | Guest/s | Layer/s | Layer low | Changed posts/s |
| --- | --- | --- | --- | --- |
| Full windows | 49.46→58.07 | 49.81→57.25 | 29.03→28.05 | 47.46→52.90 |
| 1150–1550 calls | 47.61→55.14 | 48.09→54.97 | 29.47→27.69 | 47.61→45.64 |

Coverage and blending differ. Keep PISSUE-018 open. See EXP-019
for paired 550–2000 call offscreen verification.

## EXP-020 and EXP-021 · Android display · cf27468 → phase21

[Early poll](experiments/EXP-020.md) rejected. [Bounded timing window](experiments/EXP-021.md)
retained. Three mixed steering trials each, 1280×1024, FPS enabled.
Full windows median changed HAL serials posted 52.90→57.95/s,
layer low 28.05→34.84. Dense band 45.64→54.30 changed/s and
27.69→30.00 layer low. Starting C19 medians 47.46/s and 29.03 low
overall, 47.61/s and 29.47 low dense. PISSUE-038 limits comparisons.

f1e33c3 · [EXP-022](experiments/EXP-022.md) · S9 synthetic,
156 commands. GPU ms, small/spread/stacked with alpha 1.327/4.146/4.281.
No product change or game FPS estimate.

711e3a5 + [EXP-023](experiments/EXP-023.md) · S9 fixed x86 D3D
demo. Scale 12.227→1.654 ms, guest 59.973→59.980/s. No FPS gain.

EXP-024 · Parent 22a8864. Instrumented Debug, S9 1280×1024×16.
Three quick saves took 1.662, 1.568 and 1.536 seconds. Two reloads
from load command to rebuilt process took 4.847 and 4.851 seconds,
including backup. New processes reported 50 and 49 HAL readbacks
in the first second, including cold JIT. Exclude these from FPS
comparisons. No new combat throughput or 1% low claim.

EXP-025 · 75c56ce · Three S9 replays of the user state at
1280×1024×16. Median 50.41 guest/s over reports 2–11,
41.45 guest/s and 18.00 layer 1% low during the five busy reports.
[Controls and timing breakdown](experiments/EXP-025.md).

EXP-026 · ca3b8c4 + RGB555 · Four S9 runs/variant including
switchback. [Results and limitations](experiments/EXP-026.md).
Median 5–10 s guest rate 41.85→43.73, layer 1% low 19.00→26.70.
Ten-second guest rate 50.66→51.83, layer low 19.47→28.25.
No change to the sustained 60 FPS acceptance status.

### [EXP-027](experiments/EXP-027.md) · 7da38eb plus optional texture trace

S9, 1280×1024, median of three per row. Layer averages and lows
include the 47 s intro transition or the 5–10 s replay interval.
These workloads differ. No exact pixel uniqueness measurement.

| Workload | Guest/s | Layer/s | Layer 1% low | Vulkan draws/f | Two-stage ADD/f |
|---|---:|---:|---:|---:|---:|
| Saved dip, enabled | 42.82 | 44.67 | 24.00 | 599.6 | 267.1 |
| Cold intro, enabled | 58.81 | 59.70 | 33.46 | 47.8 | 5.81 |
| Cold intro, disabled | 58.80 | 59.66 | 33.46 | 44.7 | 0.00 |

### [EXP-029](experiments/EXP-029.md) · c3e46fc media28

S9 instructor sequence, 1280×1024, three uninstrumented replays
per slot with ordinary counter logging. Medians. Different camera
timing. Layer lows include repeated presentations.

| Window | Light maps | Guest/s | Layer/s | Layer 1% low | p95 ms | Vulkan/f |
|---|---|---:|---:|---:|---:|---:|
| 5–9 s | On | 42.79 | 45.56 | 24.00 | 33.33 | 612 |
| 5–9 s | Off | 48.60 | 48.81 | 30.00 | 25.00 | 513 |
| 14–16 s | On | 31.94 | 45.38 | 24.00 | 33.33 | 1200 |
| 14–16 s | Off | 34.35 | 44.18 | 24.00 | 33.33 | 1134 |
| 4–19 s | On | 47.51 | 51.59 | 24.62 | 33.33 | 443 |
| 4–19 s | Off | 48.30 | 51.71 | 25.26 | 33.33 | 501 |

### EXP-030

[Particle strips](experiments/EXP-030.md) at 106cb6a plus the
shared renderer change. EXP-029 media28 → strip30 on the same S9.
Three fresh processes per slot per build, medians. Slot 1 on, 10 off.
Layer lows and percentiles can include repeats.

| Window | Slot | Guest/s | Layer/s | Layer 1% low | p95 ms | p99 ms | Vulkan/f | Logical/f |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 5–9 | 1 | 42.79 → 44.31 | 45.56 → 46.10 | 24.00 → 30.00 | 33.33 → 25.00 | 41.67 → 33.33 | 612.35 → 591.00 | 1083.22 → 1058.19 |
| 5–9 | 10 | 48.60 → 48.80 | 48.81 → 49.40 | 30.00 → 26.67 | 25.00 → 25.00 | 25.00 → 33.33 | 512.58 → 516.06 | 851.26 → 842.11 |
| 14–16 | 1 | 31.94 → 53.39 | 45.38 → 53.67 | 24.00 → 40.00 | 33.33 → 25.00 | 41.67 → 25.00 | 1199.55 → 334.01 | 1398.36 → 1412.46 |
| 14–16 | 10 | 34.35 → 56.49 | 44.18 → 56.47 | 24.00 → 40.00 | 33.33 → 25.00 | 41.67 → 25.00 | 1133.67 → 322.09 | 1337.72 → 1327.67 |
| 4–19 | 1 | 47.51 → 53.26 | 51.59 → 54.21 | 24.62 → 29.19 | 33.33 → 25.00 | 33.33 → 33.33 | 443.04 → 288.88 | 778.38 → 815.15 |
| 4–19 | 10 | 48.30 → 55.67 | 51.71 → 56.07 | 25.26 → 33.75 | 33.33 → 25.00 | 33.33 → 25.00 | 501.09 → 296.45 | 801.27 → 839.62 |

### EXP-032

[Disjoint fan runs](experiments/EXP-032.md). Original EXP-030
strip30 → dual32 built from 026046c plus the fan change. Medians
of three replays each, slot 1 light maps on, slot 10 off. Guest
rates use DirectDraw presents. Layer rates, 1% lows, p95 and p99
include repeats. Headers use frames per second or milliseconds.

| Window | Slot | Guest/s | Layer/s | Layer 1% low | p95 ms | p99 ms | Vulkan/f | Logical/f |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 5–9 | 1 | 44.31 → 49.54 | 46.10 → 49.71 | 30.00 → 30.00 | 25.00 → 25.00 | 33.33 → 33.33 | 591.00 → 551.62 | 1058.19 → 1155.35 |
| 5–9 | 10 | 48.80 → 49.79 | 49.40 → 50.57 | 26.67 → 36.00 | 25.00 → 25.00 | 33.33 → 25.00 | 516.06 → 425.73 | 842.11 → 1025.49 |
| 14–16 | 1 | 53.39 → 53.36 | 53.67 → 53.45 | 40.00 → 40.00 | 25.00 → 25.00 | 25.00 → 25.00 | 334.01 → 339.53 | 1412.46 → 1425.89 |
| 14–16 | 10 | 56.49 → 57.25 | 56.47 → 57.48 | 40.00 → 40.00 | 25.00 → 25.00 | 25.00 → 25.00 | 322.09 → 324.36 | 1327.67 → 1347.70 |
| 4–19 | 1 | 53.26 → 54.97 | 54.21 → 55.24 | 29.19 → 37.24 | 25.00 → 25.00 | 33.33 → 25.00 | 288.88 → 285.43 | 815.15 → 856.42 |
| 4–19 | 10 | 55.67 → 56.61 | 56.07 → 57.03 | 33.75 → 38.57 | 25.00 → 25.00 | 25.00 → 25.00 | 296.45 → 267.32 | 839.62 → 894.04 |

## EXP-033 · 221fc2a

S9 Explorer at 1280×1024. Keep EXP-032 direct-launch results separate.

Medians of three runs per [snapshot](experiments/EXP-033.md). Guest
DirectDraw presents/s, SurfaceFlinger layer/s and layer interval
statistics. The layer can receive repeats. Unique image rate unknown.

| Seconds | Slot, Lmaps | Guest/s | Layer/s | Layer 1% low | p95 ms | p99 ms | Vulkan/f | Logical/f |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 5–9 | 2 on | 48.32 | 49.60 | 34.29 | 25.00 | 25.00 | 477.76 | 1034.62 |
| 5–9 | 9 off | 53.54 | 54.61 | 30.00 | 25.00 | 33.33 | 339.11 | 846.84 |
| 14–16 | 2 on | 59.22 | 59.50 | 40.00 | 25.00 | 25.00 | 216.16 | 906.58 |
| 14–16 | 9 off | 58.18 | 58.99 | 40.00 | 25.00 | 25.00 | 211.21 | 961.72 |
| 4–19 | 2 on | 55.45 | 56.44 | 37.24 | 25.00 | 25.00 | 232.27 | 734.34 |
| 4–19 | 9 off | 56.92 | 57.54 | 36.00 | 25.00 | 25.00 | 211.49 | 709.93 |

## EXP-034 · FEX instructions per translation · S9 Explorer

919f0cc plus [diagnostic counters](experiments/EXP-034.md).
Three restores per limit and slot. Medians, no timing stages.
Layer 1% lows use SurfaceFlinger intervals, which may include repeats.

| Interval | Slot | Limit | Guest/s | Layer/s | Layer 1% low | p95 ms | p99 ms | JIT ms/f | Translations/s |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 5–9 | 2 on | 300 | 48.51 | 49.40 | 30.00 | 25 | 33.33 | 0.420 | 177.4 |
| 5–9 | 2 on | 64 | 48.37 | 50.29 | 36.00 | 25 | 25 | 0.337 | 245.8 |
| 5–9 | 9 off | 300 | 53.83 | 55.48 | 36.00 | 25 | 25 | 0.376 | 169.7 |
| 5–9 | 9 off | 64 | 54.02 | 55.11 | 40.00 | 25 | 25 | 0.289 | 235.2 |
| 4–19 | 2 on | 300 | 55.58 | 56.31 | 36.00 | 25 | 25 | 0.382 | 143.8 |
| 4–19 | 2 on | 64 | 55.65 | 56.57 | 37.24 | 25 | 25 | 0.286 | 200.1 |
| 4–19 | 9 off | 300 | 56.90 | 57.94 | 38.57 | 25 | 25 | 0.345 | 135.4 |
| 4–19 | 9 off | 64 | 57.17 | 57.87 | 38.51 | 25 | 25 | 0.250 | 189.0 |

## EXP-035 · S9 driver pipeline reuse

5576626 plus [EXP-035](experiments/EXP-035.md) before the header
validation fix in 1da1037. Same APK with and
without a persisted cache. Medians of three Explorer restores per cell.
1280×1024, FEX 300. First report measures cumulative driver creation.
Gap is the median of each run's worst complete first-report layer gap.

| Slot | File | Hits / valid | Create ms | Init ms | Gap ms | Creation through report 19 ms |
|---|---|---:|---:|---:|---:|---:|
| 2 on | cold | 7/12 | 99.702 | 0.003 | 91.67 | 103.157 |
| 2 on | warm | 12/12 | 3.336 | 0.243 | 33.33 | 6.712 |
| 9 off | cold | 6/9 | 82.889 | 0.004 | 91.67 | 85.718 |
| 9 off | warm | 9/9 | 2.420 | 0.226 | 41.67 | 5.472 |

| Interval | Slot | File | Guest/s | Layer/s | Layer 1% low | p95 ms | p99 ms |
|---|---|---|---:|---:|---:|---:|---:|
| 5–9 | 2 on | cold | 48.23 | 50.00 | 34.29 | 25 | 25 |
| 5–9 | 2 on | warm | 49.02 | 50.50 | 30.00 | 25 | 25 |
| 5–9 | 9 off | cold | 53.24 | 54.77 | 36.00 | 25 | 25 |
| 5–9 | 9 off | warm | 54.29 | 55.63 | 36.00 | 25 | 25 |
| 4–19 | 2 on | cold | 55.46 | 56.44 | 36.00 | 25 | 25 |
| 4–19 | 2 on | warm | 55.80 | 56.67 | 36.00 | 25 | 25 |
| 4–19 | 9 off | cold | 56.79 | 57.57 | 35.97 | 25 | 25 |
| 4–19 | 9 off | warm | 57.22 | 58.07 | 34.84 | 25 | 25 |

The layer can repeat frames. These are replay rates, with no unique
image or sustained combat claim. The first second is outside both FPS
windows. No creation in any 6–9 s window. Light-mapped 5–9 s lows
varied from 30 to 40 warm and 34.29 to 40 cold.

## EXP-036 and EXP-037 · S9 draw preparation

Explorer slot 2, 1280×1024, Lmaps=1, FEX 300. Three complete
samples per median. A f98ed16, B b84b886, C adds descriptor key
storage reuse. Cold means no persistent pipeline file loaded. 1%
lows refer to layer intervals that can include repeats.

| File | Interval | Guest/s A → B → C | Layer/s A → B → C | Layer 1% low A → B → C |
|---|---|---|---|---|
| Warm | 5–9 | 48.11 → 50.59 → 51.15 | 49.85 → 51.32 → 52.50 | 40 → 36 → 40 |
| Warm | 6–9 | 48.55 → 52.06 → 52.40 | 49.61 → 52.14 → 53.52 | 40 → 40 → 40 |
| Warm | 14–16 | 58.29 → 57.86 → 58.77 | 58.49 → 58.73 → 59.50 | 40 → 40 → 34.29 |
| Warm | 4–19 | 55.44 → 56.36 → 56.69 | 56.57 → 57.14 → 57.34 | 40 → 37.24 → 33.75 |
| Cold | 5–9 | 48.55 → — → 50.84 | 49.40 → — → 52.11 | 34.29 → — → 36 |
| Cold | 6–9 | 48.48 → — → 51.52 | 49.53 → — → 52.67 | 40 → — → 40 |
| Cold | 14–16 | 57.88 → — → 58.68 | 57.74 → — → 59.25 | 40 → — → 40 |
| Cold | 4–19 | 55.42 → — → 56.52 | 56.11 → — → 57.40 | 33.75 → — → 37.24 |

B was only tested warm. All median layer p95 and p99 values
25 ms. No new pipelines in 6–9 s. [EXP-037](experiments/EXP-037.md)
documents the coverage exclusions and controls. PISSUE-069 remains open.

## EXP-038 · S9 fused RGB555 conversion

Parent f46087d. Six valid fresh restores each, plain builds in
three-run batches A C C A, with timing diagnostics between halves.
Slot 2, 1280×1024, Lmaps=1, FEX 300, pipeline persistence disabled.
Medians of individual run metrics. Layer intervals can include repeats.

| Seconds | Guest/s A → C | Change | Layer/s A → C | Layer 1% low A → C | Logical draws/frame |
|---|---|---:|---|---|---|
| 5–9 | 51.07 → 51.91 | +1.6% | 52.50 → 52.86 | 34.36 → 36.36 | 1,051 → 1,084 |
| 6–9 | 52.27 → 52.53 | +0.5% | 52.74 → 53.46 | 40.00 → 37.14 | 1,040 → 1,065 |
| 14–16 | 58.73 → 58.91 | +0.3% | 59.25 → 59.50 | 40.00 → 40.00 | 929 → 910 |
| 4–19 | 56.55 → 56.80 | +0.5% | 57.42 → 57.59 | 36.62 → 35.42 | 729 → 744 |

All median p95 and p99 layer intervals 25 ms. Conversion −34.7% in
separate timed 6–9 s trials. Small replay gains with variable draw
load and mixed tail results. See [EXP-038](experiments/EXP-038.md)
and PISSUE-069, PISSUE-071. No sustained-combat claim.

## EXP-039 · FEX block exits

0295642 plus the [step 4 patch](experiments/EXP-039.md). S9 Adreno 740
Explorer slot 2, 1280×1024, Lmaps=1, FEX 300, persistence disabled.
First six valid plain replays per build and interval, median per metric.
A1–3 then B1–6 then A4–7, diagnostic batches outside the comparison.
A7 replaces A1 only at 14–16 and 4–19 s (PISSUE-054). Thermal status
0 at each capture end. The control builds have identical native runtimes.

| Seconds | Guest FPS A → B | Layer/s A → B | Layer 1% low A → B | Logical draws/frame |
|---|---|---|---|---|
| 5–9 | 51.34 → 52.05 | 52.41 → 53.37 | 36.00 → 36.00 | 1,082 → 1,063 |
| 6–9 | 52.29 → 52.53 | 52.96 → 53.48 | 34.29 → 37.14 | 1,068 → 1,071 |
| 14–16 | 59.28 → 59.14 | 59.37 → 59.62 | 40.00 → 40.00 | 917 → 940 |
| 4–19 | 56.78 → 56.88 | 57.52 → 57.74 | 37.86 → 36.62 | 735 → 735 |

All median P95/P99 layer gaps 25 ms. Layer updates can repeat.
Pooled 1% lows using only within-run gaps were 35.29 → 36.36 at
6–9 s and 37.35 → 36.75 at 4–19 s. Guest FPS increased by 0.46%
in the flyby and 0.18% over the combined interval. Changes are small
relative to run variation. No reliable sustained FPS or pacing win.
The S9 budgeted warm CPU controls took 38.1% and 40.7% less time.

## EXP-040 · Vulkan fan descriptors

[Protocol and synthetic results](experiments/EXP-040.md). A is the EXP-039
candidate on the step 4 merge base, B is 80d95af. S9 slot 2 via Explorer
with Lmaps=1, 1280×1024×16, FEX 300, Vulkan 60 Hz target and persistence
off. A1–3, B1–6, A4–6. Six valid restores per arm for every interval.
Thermal status 0 at all endpoints. Medians of run rates and statistics.
1% low and percentiles use SurfaceFlinger layer intervals. Layer events
can repeat. The guest rate counts frame submissions. Unique images remain
unmeasured. Logical draws, Vulkan draws and downloads per guest frame.

| Seconds | Arm | Guest/s | Layer/s | Layer 1% low | p95 ms | p99 ms | Logical | Vulkan | Reads |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 6–9 | A | 52.55 | 53.54 | 40.00 | 25.00 | 25.00 | 1065.70 | 493.10 | 1.01 |
| 6–9 | B | 52.85 | 53.74 | 37.14 | 25.00 | 25.00 | 1097.39 | 502.98 | 1.01 |
| 5–9 | A | 52.14 | 53.61 | 40.00 | 25.00 | 25.00 | 1061.51 | 493.57 | 1.01 |
| 5–9 | B | 52.50 | 54.00 | 38.00 | 25.00 | 25.00 | 1074.79 | 490.44 | 1.00 |
| 14–16 | A | 59.32 | 59.62 | 40.00 | 25.00 | 25.00 | 894.46 | 210.33 | 1.01 |
| 14–16 | B | 59.08 | 59.25 | 40.00 | 25.00 | 25.00 | 924.92 | 217.26 | 1.01 |
| 4–19 | A | 56.86 | 57.69 | 39.29 | 25.00 | 25.00 | 737.27 | 239.06 | 1.01 |
| 4–19 | B | 57.00 | 57.86 | 38.62 | 25.00 | 25.00 | 739.73 | 237.88 | 1.01 |

Guest FPS at 6–9 s in capture order within each arm

* A 52.60, 53.14, 53.05, 52.51, 52.40, 52.13
* B 54.05, 52.41, 52.88, 52.65, 53.03, 52.82

The first triplets moved from 53.05 to 52.88, the last from 52.40 to
52.82. The overall +0.57% is within observed variation. Actual Vulkan
draws/frame increased in the plain flyby with 3% more logical work.
The separate traced A/B demonstrates fewer switches. No new pipelines
in the plain flyby. Pooled layer lows at 6–9 s were 37.50 → 36.36,
at 4–19 s 39.02 → 38.08. PISSUE-069 remains open. The 18.92 ms guest
interval still needs about 2.25 ms for 60 FPS.
