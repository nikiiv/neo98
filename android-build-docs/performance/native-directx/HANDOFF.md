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
