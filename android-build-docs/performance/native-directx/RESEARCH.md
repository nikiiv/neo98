# Feasibility · EXP-014

**Keep the installed runtime for this workload.** The 47 s intro on
SM-X910 supplies little translated DX work to remove, and the original
already batches calls. This finding is specific to the measured scene.
It does not establish a bound for combat, launch, other games or drivers.

## Dynamic path

COM14b loaded SRD3D, DDRAW and D3DIM700. The trace saw SRD3D call slot 0
with the full IDirect3D7 IID F5049E77-4861-11D2-A407-00A0C90629A8, then
IDirect3D7 slot 4 with 84E63DE0-46AA-11CF-816F-0000C020156E during setup
and again entering the mission. This is the ordinary HAL, without a T&L
or RGB request observed. The active device methods, HAL DP2 traffic and
Adreno draws corroborate successful creation. An installed DirectX 9
environment can supply this Direct3D 7 interface. No D3D9 replacement
is indicated. See sdk/dx/d3d.itf for GUID and slot definitions.

In 2,664 guest frames, the device table observed 546.62 DrawPrimitive
(slot 25) and 4.75 DrawIndexedPrimitive (26) calls per frame. All 551.37
carried XYZRHW on entry. No XYZ, strided or VB draws observed. No matrix
or light DP2 changes. The application side supplied screen-space positions
before D3DIM700. The evidence cannot distinguish calculation by the EXE
from calculation by its own DLLs. Advertising or forcing another device
cannot move those already computed transforms to the GPU. Vulkan still
converts the submitted vertices for rendering.

BeginScene, EndScene and Clear occurred once per frame. SetRenderState
14.92, PreLoad 14.23, SetTexture 16.42, SetTextureStageState 14.10.
About 614 observed device methods/frame. Surface Flip 1.00, Lock 1.14
and Unlock 1.14. Counts are observational, not all DLL exports. Some
methods may share entries. The API count need not match hardware draws.
COM14b recorded 549.73 backend Draw entries, 4.75 indexed, 1.002 DP2
packets and 118.85 ordinary FEX syscall visits per frame across all APIs.
A direct gate per device method could add roughly five times the existing
total visit count. At 0.265 ms saved, even 432 ns per device method would
spend that entire budget, before native implementation and copies.
The SDK batches below its own COM boundary. It cannot retroactively
amortize x86-to-host calls already made.

## Arithmetic and limits

[Per-module results](BENCHMARKS.md). Three estimates of executing DDRAW
and D3DIM700 blocks yield 0.232–0.284 ms/frame, median 0.265. That is
the scale of direct translated work potentially removable, not a hard
upper bound on secondary effects like JIT misses or changed batching.
Native state, validation and COM would still have costs. Neither waiting
nor conversion on a guest writable surface disappears with translation.

| Hypothetical serial ms removed | From 58.57 layer/s | From 52.64 changed posts/s |
| ---: | ---: | ---: |
| 0.265 | 59.49 | 53.38 |
| 0.5 | 60.34 | 54.06 |
| 1 | 62.21 | 55.56 |
| 2 | 66.34 | 58.83 |
| 2.6 | 69.09 | 60.99 |
| 3 | 71.06 | 62.51 |
| 4 | 76.49 | 66.68 |

Uncapped arithmetic only, 1000 / (1000 / rate − saving). The first
column needs 0.407 ms to reach 60 and the second 2.330 ms, under the
unrealistic serial assumption. The rates come from different EXP-012
builds. Changed posts are not a serial execution cost or unique scans.
The 60 Hz guest, overlapping work, repeated pictures and pacing preclude
using the table as a forecast. Test option C on its own merits.
## Updated ceiling after EXP-015

For the new 58.81 layer/s median the serial gap is 0.337 ms.
For 53.82 changed posts/s in separate profiles it is 1.914 ms. Removing
all 0.246 ms of median direct DX translation at zero replacement cost
would give 59.67 and 54.54/s respectively under the same simplistic
model. Even this would leave the slow frames unexplained. No combat
module profile was collected. The [x86 SDK demo](CONTROL.md) emphasizes
the need to include CRT execution and verify identical geometry.
