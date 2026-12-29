# 1280×1024 matched pilot windows

All builds share a 1280×1024 guest at 60 Hz. For device sessions capture
the interval and report at least 3 separated flights per uninstrumented build.
The physical layer event rate includes possible visual repeats. One title
visit and briefing are outside each window. Shots stored privately.
All timings in ms. Work is Vulkan commands per DirectDraw event. CPU rates
are the two busiest Android threads. 1% uses slowest elapsed display gaps.

| ID | DX/s | Submissions/s | Posts/s | Layer/s | Mean | p50 | p90 | p95 | p99 | 1% | Var, ms² | Over | Work | Reads/frame | CPU % | RSS MiB | Thermal |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| C1280-A | 52.06 | 52.06 | 52.10 | 52.21 | 19.15 | 16.67 | 25.00 | 25.00 | 25.00 | 32.54 | 17.91 | 482 | 583.7 | 1.000 | 79, 74 | 518.5 | 0 |
| C1280-B | 51.68 | 51.72 | 51.72 | 51.73 | 19.33 | 16.67 | 25.00 | 25.00 | 33.33 | 28.66 | 18.96 | 497 | 581.1 | 1.001 | 79, 74 | 523.2 | 0 |
| C1280-C | 52.41 | 52.41 | 52.41 | 52.53 | 19.04 | 16.67 | 25.00 | 25.00 | 25.00 | 34.29 | 16.52 | 458 | 582.0 | 1.000 | 79, 75 | 514.7 | 0 |
| F1280-A | 51.94 | 51.94 | 52.01 | 52.08 | 19.20 | 16.67 | 25.00 | 25.00 | 25.00 | 32.54 | 18.08 | 491 | 577.4 | 1.000 | 79, 74 | 527.5 | 0 |
| F1280-B | 52.58 | 52.58 | 52.58 | 52.53 | 19.04 | 16.67 | 25.00 | 25.00 | 25.00 | 29.54 | 18.20 | 456 | 582.6 | 1.000 | 79, 76 | 522.3 | 0 |
| F1280-C | 52.11 | 52.08 | 52.15 | 52.23 | 19.15 | 16.67 | 25.00 | 25.00 | 25.00 | 32.54 | 17.71 | 478 | 582.2 | 0.999 | 79, 74 | 521.0 | 0 |
| R1280-A | 50.73 | 50.77 | 50.73 | 50.83 | 19.67 | 16.67 | 25.00 | 25.00 | 33.33 | 29.54 | 19.66 | 539 | 571.1 | 1.000 | 80, 73 | 513.5 | 0 |
| S1280-A | 51.20 | 51.23 | 51.23 | 51.31 | 19.49 | 16.67 | 25.00 | 25.00 | 25.00 | 40.00 | 15.92 | 525 | 576.3 | 1.000 | 80, 41 | 530.4 | 0 |
| S1280-B | 50.97 | 51.01 | 50.94 | 50.88 | 19.66 | 16.67 | 25.00 | 25.00 | 25.00 | 36.23 | 16.79 | 545 | 581.4 | 1.000 | 80, 41 | 526.5 | 0 |
| S1280-C | 51.80 | 51.80 | 51.80 | 51.78 | 19.31 | 16.67 | 25.00 | 25.00 | 25.00 | 39.18 | 15.76 | 499 | 582.0 | 0.999 | 79, 40 | 517.1 | 0 |
| T1280-A | 50.52 | 50.55 | 50.66 | 50.69 | 19.73 | 16.67 | 25.00 | 25.00 | 33.33 | 30.00 | 20.89 | 544 | 568.4 | 1.001 | 80, 73 | 523.6 | 0 |

## Group medians with run ranges

Use individual traces for flight pressure. Do not mix the stage variant into
the control. Groups are listed in filename order, while installation order is
T-A, C-A, C-B, F-A, F-B, C-C, F-C, S-A, S-B, S-C, R-A. These
are scripted device pilots. C uses the symbolized profile, T the stage scopes,
R adds read attribution to T. F changes only the 565 color routine, S adds the point sampler. C→F isolates
EXP-005. F→S isolates EXP-006. Each cold start gets an identical selector.

| Tag | Flights | Guest FPS | Layer FPS | 1% low | p95 | p99 | Draws / frame |
| --- | --- | --- | --- | --- | --- | --- | --- |
| C | 3 | 52.06 (51.68–52.41) | 52.21 (51.73–52.53) | 32.54 (28.66–34.29) | 25.00 (25.00–25.00) | 25.00 (25.00–33.33) | 582 |
| F | 3 | 52.11 (51.94–52.58) | 52.23 (52.08–52.53) | 32.54 (29.54–32.54) | 25.00 (25.00–25.00) | 25.00 (25.00–25.00) | 582 |
| R | 1 | 50.73 (50.73–50.73) | 50.83 (50.83–50.83) | 29.54 (29.54–29.54) | 25.00 (25.00–25.00) | 33.33 (33.33–33.33) | 571 |
| S | 3 | 51.20 (50.97–51.80) | 51.31 (50.88–51.78) | 39.18 (36.23–40.00) | 25.00 (25.00–25.00) | 25.00 (25.00–25.00) | 581 |
| T | 1 | 50.52 (50.52–50.52) | 50.69 (50.69–50.69) | 30.00 (30.00–30.00) | 25.00 (25.00–25.00) | 33.33 (33.33–33.33) | 568 |
