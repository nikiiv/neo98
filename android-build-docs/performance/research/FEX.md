# CPU translation · PERF-006 · IN PROGRESS

The adapter in tools/host_fex_cpu.cpp uses a 32-bit guest on ARM64. The
pinned patch charges every block head including loops, and the signal path
handles invalidation. Default multiblock on, instruction cap 300, L2 on.
NEO98_FEX_MULTIBLOCK=0 is an isolated control. Never change page access,
code write guards, memory ordering or x87 guarantees for benchmark scores.
The Android stats field is a cumulative translation count. NEO98_FEX_STATS
in the desktop host prints per-second compilations, compile time, clears,
range invalidations, SMC drops, memory faults, JIT exits and budget exits.
stderr needs a capture route on Android. The timed variant samples compile
time from the same patched statistics and counts translated returns.
Translated wall time includes compilation and traps. Translation count is
not an L1 miss count.

## Startup caching

Cost upper bound for eliminating compilation alone is the observed CompileNs
delta on the critical path. Compare cold launch, restart and active targeting.
Linking cached code across launches would require stable code identity,
feature/version matching, address relocation, invalidation and W^X-safe
reconstruction. Study the pinned revision before designing an on-disk format.

## Ahead-of-time compilation

Track independently from warm block lookup. Begin with the library and
the application adapter boundary. Require separate cold-start, first-use
and warm-window measurements before enabling an offline compilation flow.
The synthetic host renderer never executes FEX.

Feature detection uses getauxval AT_HWCAP and AT_HWCAP2 on Android. CRC,
atomics, RCpc, AES and additional ARM flags are selected individually.
TSO switches are disabled by the adapter's fiber scheduling model.
Reread the reduced x87 precision policy before comparing workloads.
B1280 samples show roughly 2–9 new blocks/s during the interval and a
higher cold burst (see device log). T1280-A measured a 0.130 ms compile
delta per frame. Compile time alone cannot supply the entire shortfall.
Compare block lookup and execution costs separately.

## EXP-013 · Budget polling

Budget returns dominated the ExecuteThread return count in D12b, yet
reducing them by about three quarters in DF13 yielded no material
incremental FPS on the untimed pair. Retain the original 256-block checks.
Gate visits and translated returns are independent counts. Scope time for
translated execution includes nested Runs, Vulkan work inside the syscall
handler and waiting. It cannot be subtracted from the frame interval to
estimate guest CPU. See [measurements](../experiments/EXP-013.md).
