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

## EXP-034 · Translation caching on the pinned Android build

The Android adapter in tools/host_fex_cpu.cpp returns no executable
file section from LookupExecutableFileSection. The pinned FEXCore
source under build/android/fex/source/FEXCore/Source/Interface has
Config/Config.json.in EnableCodeCachingWIP disabled by default.
Core/DiskCache.cpp Lookup takes the anonymous path without a file
section. If anonymous caching is disabled, that path misses. If
enabled, the prefix decoder and byte hashing take pointers directly
from the guest PC and subblock addresses. Validation likewise reads
guest extents through GuestRIP. Core/Core.cpp passes a raw StartAddr
span to Store. The patched 32-bit guest normally uses a translated
window, including the code view and host-page side mappings.

Do not enable disk caching via a flag in this adapter. Before even a
cold-start trial, provide a validated read path for those extents,
audit cached host relocations for per-process pointers, separate
build, configuration and host feature identities, preserve code
marks and page invalidation, and verify executable memory protection.
No private executable cache was created. No AOT trial. Saving all
of the measured 0.420 ms of compilation on the slot 2 critical path
would move 48.51 to about 49.52 guest/s at identical work, before
paying for lookup or relocation. This bound only concerns compilation
during the flyby. It says nothing about improving translated execution
itself or reducing cold startup time.

## EXP-039 · Budget checks in generated code

The 32-bit guest multiblock counts every real guest block head. FEX
uses a dedicated ARM64 register and tests its sign after decrementing
without setting flags. In patch 0002 the common case took a TBZ to
skip a copy of the complete exit sequence at every head. Patch 0019
uses TBNZ to reach an out-of-line exit on exhaustion. No changes to
the adapter's returned count, pending stop checks or clock polling.
Each cold entry selects a constant guest RIP. Because the spill
allocation is per translation, all heads can share one ResetStack
and the existing dispatcher stop handler. The store of RIP precedes
the stack reset, which only adjusts host SP and may use TMP1.

A bit-test branch can exceed 32 KiB. Use tbnz_OrRestart and
BindOrRestart so FEX widens the branch and re-emits the translation.
Discard offsets from the previous attempt. Verify with a forced
large synthetic translation ending in a write-protected guest store.
See [EXP-039](../experiments/EXP-039.md). No persistent translations
or changes to executable page policy. The budget benchmark recompiles
many more overlapping entry points than the game. It is intentionally
sensitive to instruction footprint. No hardware I-cache miss metric
was collected, so the exact cause of the synthetic gain remains open.
