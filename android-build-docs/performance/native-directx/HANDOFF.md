# DirectX handoff

d367c4a plus EXP-014. [Results](BENCHMARKS.md), [decision](ARCHITECTURE.md)
and [device evidence](RESEARCH.md). Leave the Microsoft runtime selected.
PC14a/b/c are three 47 s S9 CPU traces, TC14a is the contemporary scoped
control and COM14b identifies IDirect3D7, HAL and XYZRHW. Exclude COM14a
from device counts. PISSUE-021 covers the reason.

[EXP-015](../experiments/EXP-015.md) reduced median DP2 by 0.305 ms
with identical readback counts. PC15abc and COM15 confirm the small
translation share and standard HAL choice. No new COM
adapter unless another workload demonstrates materially higher translated
runtime cost. The next broad bottleneck remains PISSUE-018.
[EXP-016](CONTROL.md) completed on the API 36 emulator and S9 after
7d7e200. The x86 SDK control is private. Both devices are back on their
previous builds and selectors. Keep the shared depth fix. For replication
preserve build/android/perf/dxlayout, dxlayout.c, rebuild16.py and stat16.py
before cleaning. Do not distribute diagnostic APKs. PISSUE-026 is open
for HAL image parity. Only the T&L control matched, and showed no FPS
advantage. No native acceleration gain established. Return to measuring
changed guest serials, SurfaceFlinger latching and the lock/scale path.
Do not count idle frames in later combat acceptance.
