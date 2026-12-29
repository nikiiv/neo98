# EXP-014 · S9 Ultra, 1280×1024, 47 seconds

Parent d367c4a. Same intro and tablet controls as EXP-012. Reported
layer events include repeats. Each row uses separate one-second deltas
inside the window for guest and CPU data. All three profiles reported
thermal status 0 at the endpoints. APKs and folders under build/android/perf/.

| Run | Layer/s | 1% low | Guest/s | Changed serials posted/s | Frames | Worker CPU ms/f | All JIT PCs ms/f | DDRAW + D3DIM700 ms/f |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| V12abc Debug median | 58.57 | 26.88 | 58.71 | — | — | — | — | — |
| V12g guarded Debug | 58.30 | 26.88 | 58.35 | — | — | — | — | — |
| DV12g timed | 57.96 | 29.22 | 57.45 | 52.64 | 2653 | — | — | — |
| TC14a timed repeat | 58.19 | 24.71 | 58.30 | 52.57 | 2690 | — | — | — |
| PC14a | 58.62 | 29.47 | 58.02 | 52.32 | 2677 | 13.145 | 1.876 | 0.284 |
| PC14b | 58.51 | 28.47 | 57.96 | 52.82 | 2674 | 13.119 | 1.972 | 0.265 |
| PC14c | 58.23 | 30.26 | 58.13 | 53.24 | 2626 | 13.044 | 1.804 | 0.232 |

PC median vs three untimed runs −0.06 layer/s and −0.69 guest/s
(−1.18%). Compared with TC14a alone −0.28 guest/s. Changes include
timing scopes, the profiling build and workload variation. No reliable
causal improvement in lows. Per-module hits out of 8,694 / 8,673 / 8,490
worker samples, respectively.

| Image | a | b | c | Median estimated CPU ms/frame |
| --- | ---: | ---: | ---: | ---: |
| LANCER.EXE | 690 | 705 | 660 | 1.043 |
| SRD3D.DLL | 215 | 223 | 206 | 0.325 |
| D3DIM700.DLL | 180 | 159 | 142 | 0.241 |
| DDRAW.DLL | 8 | 16 | 9 | 0.014 |
| WINVFX16.DLL | 96 | 157 | 111 | 0.171 |
| DSOUND.DLL | 8 | 9 | 7 | 0.012 |
| DINPUT.DLL | 1 | 1 | 3 | 0.002 |
| Unattributed guest | 9 | 11 | 10 | 0.015 |

No SRDDRAW, D3DIM, D3D8 or D3D9 load seen. The combined DX estimate uses
per-run sums before the median. 514 of 25,857 samples, about 2% of worker
CPU. First builds logged module loads and block map sizes, without explicit
unload/cache counters. The final analyzer also checks those when present.
JIT entry matches include translated bookkeeping but exclude compiler CPU.

PC14b representative wall scopes, ms/frame. JIT compile 0.200, DP2
1.913 including Vulkan draw 1.231, submit 0.133, download 7.322 including
wait 4.022 and conversion 3.305, GPU timestamp 3.454, pacing 2.474 and
parallel scaling 12.219. Never sum them. One writable read per frame.
The nested ExecuteThread timer alone reports 31.461 ms/frame.

PC14b averaged 548.44 calls at the Vulkan draw entry, 5.81 indexed,
843.93 primitives, all XYZRHW. 122.64 syscall gates of all kinds, 1.239 DP2
packets, 576.56 command headers (~465/packet), 4,654 command bytes and
10,758,708 vertex bytes per frame. 10,709,141 bytes were previously read
prefixes. Zero Grow reallocations, 14.75 render and 30.27 stage assignments
including 0 and 7.94 equal prior values respectively. Equality alone does
not prove a state assignment can be dropped. No SetLight or SetTransform.
0.031 packets/frame indicated user-memory vertices. This is a HAL flag,
not evidence of an API-level VB call.

Private dx14pc.apk SHA256 1c4e87d1bfae70025e2e5d124932a5bd15f0c0b45ac8c7ee0c689283dc211b80.
TC14a reused dv12g.apk. Untimed digests in EXP-012.
## [EXP-015](../experiments/EXP-015.md) confirmation

S9 PC15a/b/c recorded 200/164/156 DDRAW + D3DIM700 samples out of
8657/8736/8721 worker samples (0.301/0.246/0.234 ms per Flip). COM15
identified SRD3D as caller for IDirect3D7 and HAL again. 626.345 Device7
methods/frame including 549.997 DrawPrimitive, 10.594 DrawIndexedPrimitive,
all XYZRHW. 16.544 SetTexture, 18.448 SetTextureStageState, 13.640
SetRenderState and 14.117 PreLoad. No observed draws from a vertex buffer.
Do not infer no internal buffers. Timing and method runs are separate.
## EXP-016 · [S9 SDK demo comparison](CONTROL.md)

Three 600-frame trials per runtime and device mode. The two T&L paths
both reached 60 guest/s, with identical scene crops. HAL about 59.99 on
both, different geometry at the renderer and different pixels. No claim
of a native runtime performance uplift.
