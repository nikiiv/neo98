# S9 dense combat · PERF-013 / EXP-019

## Interpretation · mixed steering

The tester reported manually steering toward randomized enemy positions
in each scenario, in addition to the automated input. Treat **all** S9
flights in EXP-019 through EXP-021 as mixed-input observations. The
script time stamps document only injected events. The camera, elapsed
time facing ships, texture mix and nebula coverage varied. Even the
same draw count can cover very different numbers of blended pixels.
Pre/end images bracket the measurement and do not locate the scene
within individual telemetry intervals. Do not assign causal FPS
changes to a build or to the nebula from these flights alone. Only
the offscreen comparisons control geometry and input across builds.

Three control rounds, same settings and script. For each timed Profile
run, restrict the second table to complete telemetry intervals averaging
1,150–1,550 input calls/guest update. Group by input regardless of
result. Same game and keyboard sequence can still yield different
targets, visibility, pixel coverage, effects and numbers of ships.

| Run | Layer/s | Layer 1% low | Guest/s | Serial changes posted/s | P95 / P99 ms | Peak RSS MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| C19a | 51.34 | 24.30 | 51.80 | 49.67 | 25 / 33.33 | 625 |
| C19b | 48.01 | 29.51 | 47.42 | 47.46 | 25 / 33.33 | 627 |
| C19c | 49.81 | 29.03 | 49.46 | 45.20 | 25 / 33.33 | 647 |
| L19a | 55.90 | 24.88 | 58.67 | 53.99 | 25 / 33.33 | 613 |
| L19b | 56.15 | 28.73 | 56.94 | 49.13 | 25 / 33.33 | 609 |
| L19c | 56.80 | 30.42 | 57.75 | 51.87 | 25 / 25 | 618 |

| Dense | s | Input | Blend | Commands | Guest/s | Changed/s | Draw ms | Fence ms | Convert ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| C19a | 14.06 | 1317 | 1049 | 1317 | 48.22 | 48.14 | 3.09 | 5.47 | 3.50 |
| C19b | 28.10 | 1337 | 1068 | 1337 | 47.61 | 47.61 | 3.18 | 5.56 | 3.48 |
| C19c | 12.06 | 1326 | 1054 | 1326 | 46.52 | 46.19 | 3.23 | 5.48 | 3.59 |
| L19a | 0 | – | – | – | – | – | – | – | – |
| L19b | 17.05 | 1336 | 1061 | 152 | 55.77 | 46.62 | 2.28 | 2.45 | 3.36 |
| L19c | 8.02 | 1320 | 1050 | 120 | 56.98 | 48.88 | 2.23 | 2.22 | 3.43 |

L19a–c used the **superseded** list19t prototype without the second
texture stage guard. Only two qualifying runs. L19a had enemies visible
but peaked around 1,085 calls per input interval. This is why the
full sample and conditional results cannot be interchanged. The
GPU fence wait dropped substantially in both matched trials. Repeated
DirectDraw serials (PISSUE-018) limit evidence for actual display gains.
All six captures are at thermal status 0. No assertion about audible
quality or actual scanout uniqueness.

## G19 · Single-stage fan guard

Same input script and 30 s layer window. Profile with timings on the
same retail S9 Ultra. All captures separate new game launches from
Explorer. Peak values are process RSS over each window, not leak tests.

| Run | Layer/s | Layer 1% low | Guest/s | Changed/s | P95 / P99 ms | Peak RSS MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| G19a | 54.10 | 24.00 | 58.07 | 51.02 | 33.33 / 41.67 | 616 |
| G19b | 57.25 | 28.05 | 58.53 | 52.90 | 25 / 33.33 | 621 |
| G19c | 57.28 | 31.30 | 57.92 | 53.26 | 25 / 25 | 632 |

| Dense | s | Input | Blend | Commands | Guest/s | Changed/s | Draw ms | Fence ms | Convert ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| G19a | 4.01 | 1313 | 1043 | 375 | 55.10 | 42.13 | 2.52 | 2.69 | 3.40 |
| G19b | 5.02 | 1243 | 965 | 115 | 56.60 | 45.64 | 2.08 | 2.25 | 3.41 |
| G19c | 6.02 | 1297 | 1023 | 459 | 55.14 | 47.33 | 2.58 | 2.90 | 3.22 |

| Dense | Layer/s | Layer low | P95 ms | P99 ms | Gaps | Repeats/guest |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| C19a | 48.87 | 31.11 | 25 | 25 | 685 | .015 |
| C19b | 48.09 | 29.47 | 25 | 33.33 | 1350 | .010 |
| C19c | 47.05 | 27.69 | 25 | 33.33 | 567 | .018 |
| G19a | 47.70 | 24.00 | 41.67 | 41.67 | 188 | .100 |
| G19b | 54.97 | 27.69 | 25 | 33.33 | 273 | .165 |
| G19c | 55.08 | 36.92 | 25 | 25 | 330 | .139 |

The median per run improved from 47.61 to 55.14 guest updates/s
(+15.8%). Draw recording reduced from 3.18 to 2.52 ms, GPU fence wait
from 5.48 to 2.69 ms. The latter is inside download. Incoming calls
were similar, though G19 has 15.05 s in band vs 54.22 s for C19 and
the primitive mix varies. G19a had 2,157 primitives per update and
43 texture changes, vs 1,848 and 19 in C19a. Compare to the deterministic
sweep to see isolated renderer performance. Repeats increased and
changed posts fell from 47.61 to 45.64/s in the band, despite 48.09
to 54.97 layer/s. Dense 1% lows 29.47→27.69 have very small samples
(only two worst intervals in G19a). No pending image replacements in
any of these bands. The full window layer rate median is 49.81→57.25,
low 29.03→28.05. At thermal status 0 throughout recorded endpoints,
S9 battery temperature was 27.3–28.0 °C. HUD, enemies and shots
present in captures. Normal game exits and Explorer returns. These
are renderer improvements, not 60 unique FPS acceptance.
