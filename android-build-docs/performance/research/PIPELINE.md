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
android.surfaceflinger.frametimeline. The query did not list gpu.renderstages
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
