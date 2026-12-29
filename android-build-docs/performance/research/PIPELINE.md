# Cost attribution map

Reading c03de55, before architectural experiments. The screen and guest
surface have different owners. The CPU-visible semantics are the acceptance
boundary.

* src/x86_ddhal.cpp HalDrawPrimitives2 reads guest command streams. Each
  packet can call Draw many times. The Vulkan counter advances at the end
  of an actual vkCmdDraw or vkCmdDrawIndexed. An early reject does not count.
  Clear is separate. Hardware primitive count is still unknown until capture.
* A batch can end at texture hazards, target switches or the descriptor
  threshold. Pipeline and descriptor tables exist already. The command
  stream binds graphics state and dynamic viewport, scissor, bias and
  stencil on every draw. Count actual changes before caching.
* HalFlip normally calls HalSync on view.bits. Check the Lock and Blt
  paths too. DownloadColor asks Submit(true) for a copy at the end of the
  pass. Wait waits on the existing fence. A stale staging copy can require
  another submit. Color copy, fence wait, CPU quantization and optional
  KeepFull (support subsequent guest reads or edits of 16-bit surfaces)
  are separate stages. One readback per frame is a correlation. Tag callers
  and check surface identity, write intent and lock coverage before eliding.
* tools/vulkan_present.h and tools/host_vulkan.cpp support resident images on
  X11 and Linux display scanout. AttachAndroid serves the graphics probe.
  platform/android/guest.cpp instead calls User::Render on the guest worker.
  Dirty images are copied into a single pending CPU vector. A second worker
  locks Android's window, fills bars, scales and swaps channels, draws optional
  statistics and posts. Scale divides per x on each row in the point path.
  Coverage filtering for fractional desktops is a separate path. Preserve
  it. The window and the guest can overlap, so adding both durations
  double counts time.
* A busy HAL, USER renderer, API dispatcher or syscall on the guest worker
  delays the next guest block and screen publication. src/x86_ddraw_driver.cpp
  PaceFrame charges the caller a deferred wait until the emulated blank.
  Early sleepers can yield to other guest work. Preserve refresh semantics.
* Audio callback and input interception run across separate threads. Inspect
  AAudio starts, counters, discontinuities and xruns separately. Images and
  log counters cannot certify audible continuity or physical input latency.

## On-device evidence collection

S9 shell exposes Perfetto linux.perf and
android.surfaceflinger.frametimeline.renderstages
or gpu.counters. ADB --latency archives layer evidence with a physical
8.33 ms update period during active input. Reserve heavier tracers for
diagnostic rounds. Stage wall times overlap with framework calls and each
other. A profiled run needs an identical uninstrumented control.

For an instrumented build, Vulkan timestamps bracket one command buffer
when supported. Resolve only after its existing fence signals. Fence wall
time includes driver and queuing delay. GPU timestamps include stalls within
a submission. Neither is GPU utilization.

On the S9 simpleperf stat -p PID -e cpu-clock rejected kernel samples.
The suggested cpu-clock:u failed with an unsupported event modifier.
Use the per-thread stat fallback for the baseline. Control scheduling and
Doze via observation only. Do not change global device settings. There is no queue-idle call added.

The regular guest and FEX lifetime is unchanged. Android presenter tracks
the DirectDraw serial in the image slot and counts overwrites and repeated
successful posts in timing builds. Exact display attribution still requires
Android frame timeline correlation.

## Provisional ranking · R1280-A

[Read reasons](../experiments/EXP-008.md). The measured guest period was
19.71 ms at 571 draws per serial. To reach the 16.67 ms budget in this
scene requires about 3.04 ms of critical-path reduction. The ranking uses
inclusive times and ownership. It cannot order every guest instruction.

1. Synchronous color download. 7.329 ms on the guest worker. Wait 4.051 ms
   overlaps 3.397 ms of submitted device time. CPU conversion 3.276 ms,
   including 0.535 retention. Writes permitted on every consuming lock.
   This also creates work at the next reuse. The [controlled fixture](../reports/LOCKS.md)
   explains why initial read-only results underpredicted costs.
2. Guest graphics dispatch and surface preparation. 7.049 ms DrawPrimitives2
   includes 1.199 ms in the recorded draw body with 0.391 in bindings,
   0.122 in vertex preparation. Check target decoding, restore, driver,
   state changes and callbacks before charging the difference to command
   processing. No steady-state pipeline creation in this sample.
3. Presentation capacity on the parallel worker. 14.495 ms includes 13.044
   scaling, 0.632 window acquisition and 0.817 post. No replaced pending
   serials. [Column-map experiment](../experiments/EXP-006.md) lowered
   thread demand without improving median guest throughput.
4. Immediate lower priorities in this window. Compile 0.110 ms, audio callback
   0.017 ms, input handler 0.004 ms, pacing timer 0.002 ms. None measures
   physical latency, all guest mixing or total time in translated code.

Unranked work includes translated execution, guest math, state preparation,
cross-thread waits and Android composition. Pump 17.472 ms overlaps worker
activity. The 36.846 ms translated timer is reentrant. No exclusive CPU,
unique-panel, clock-control or thermal-soak claims.

## EXP-012 · S9 first 47 seconds · 1280×1024

Compare diagnostic Profile builds with the stock 256-block FEX poll.
Both report one full clear and one read per writable lock each frame.
Submission policy is unchanged. Per guest frame, ms.

| Scope | D12b | DV12g |
| --- | ---: | ---: |
| Completed guest frames / interval | 2138 / 46.214 s | 2653 / 46.183 s |
| Vulkan draws per frame | 556.66 | 556.36 |
| Color decode, restore and staging copy | 5.587 | 0 (no calls) |
| DP2 inclusive | 7.556 | 1.930 |
| Download inclusive | 7.996 | 7.548 |
| Fence wait | 4.361 | 4.050 |
| Conversion inclusive | 3.640 | 3.502 |
| Scale on presenter | 13.266 | 12.135 |
| JIT compilation | 0.241 | 0.210 |
| Changed DirectDraw serials posted per second | 46.24 | 52.64 |

One diagnostic per variant. No restoration calls after the change,
one color read per guest frame still charged to Lock. Remaining time
includes GPU waiting and conversion. Scale runs independently on the
presenter thread. HalPresents counts flips and some writes to the
primary. USER can publish between increments. In src/x86_app.cpp
ComposeIfQuiet may call ScanoutScreen, which increments USER's frame
serial even in a quiet exclusive scene. Android checks for publication
on a 16 ms interval after returning from Pump. In DV12g only 0.916
new HalPresents serials per guest present reached post, with 0.096
repeats and 0.000 pending replacements. Neither a pixel identity test
nor the layer's actual presentation record. Align these events to
explain the remaining stalls before modifying the cadence.
