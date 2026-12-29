
# S9 dense combat · PERF-013 / EXP-019

Three control rounds, same settings and input. For each timed Profile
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
