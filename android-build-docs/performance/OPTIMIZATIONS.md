# Decisions

Preserve the c03de55 binary for comparisons. Record rejected variants
and the conditions for retry here. Require combat measurements before
adopting changes.

## EXP-002 · PASSED build verification · Build type

Hypothesis: optimized code with assertions disabled might reduce CPU time.
[Generated command audit](research/BUILD.md) finds an already optimized
baseline. Measure the profile APK without timing scopes before interpreting
any costs on the timing variant. Deploy only the compatible local signature.

* EXP-005 · FAILED flight improvement at equal typical draw density. Archive.
* EXP-006 · DEFERRED. Less second-thread work but lower median throughput.
* EXP-007 · DEFERRED. Wide control dispersion and small median effect.
* EXP-008 · PASSED attribution in one flight. Preserve writable-lock readbacks.
* EXP-009 · PASSED matched-output diagnostic. Use writable and read-only pairs.

* EXP-010 · FAILED. Reverted the full-word restoration mask. Control faster on the light case.

* EXP-012 · PASSED intro and synthetic gates. Keep full color overwrite
  knowledge on the performance branch. No release sign-off. Prove the
  warmed combat and platform gates independently. PISSUE-018 remains.
* EXP-013 · FAILED. Retain the 256-block FEX poll. Longer intervals
  produced no repeatable throughput or low-FPS gain.

* EXP-015 · PASSED for copied bytes and DP2 time. Keep the span change on the performance branch. No change to lock or Flip.

* EXP-016 · DEFERRED native bridge. No measured S9 uplift. Retain the shared D24S8 correctness fix only.

* EXP-017 · PASSED. Check runnable children before sleeping on Explorer's message wait. Session DX telemetry includes the game.

* EXP-018 · PASSED. Shorten idle waits for a pending paced child. Median 57.19 layer/s from Explorer. PISSUE-018 remains.

## EXP-019 · Retain guarded batching for rendering

See [dense results](reports/DENSE.md). Adjacent small fixed-function
draws with identical effective Vulkan state. Keep multi-stage fans as
originally submitted. No readback, guest timing or FEX changes. Avoid
primitive restart (PISSUE-035) and multi-stage expansion (PISSUE-036).
Still need to turn the saved GPU wait into consistent presentation.

## EXP-021 · Retain bounded Android sampling

[Results](experiments/EXP-021.md) versus cf27468. Use changed USER
and HAL serials to align the next exclusive poll. Give the next flip
up to 8 ms slack, then restore 16 ms periodic sampling. EXP-020 only
allowed early sampling, which increased repeats in dense scenes.

EXP-023 · Keep eight-pixel ARM64 point sampling on Android game
enlargement. Verified identical output and in-app Paint 13.622→3.273
ms. PISSUE-040 limits any prediction about end-to-end throughput.

EXP-026 · Keep ARM64 RGBA to dithered RGB555 for applicable
Vulkan surfaces. Verified actual masks, channel equivalence,
and S9 5–10 s guest rate gain of 4.5%. EXP-005 RGB565 remains
reverted. Preserve full-color sidecar and writable synchronization.

EXP-030 · Keep ordered joins for adjacent nonindexed solid
four-vertex strips with matching effective Vulkan state. Repeat
endpoints only for actual joins, at most 11 quads per 64 vertices.
No change to indexed, packed, programmable, multi-stage, CPU-device
or Glide paths. See [measurements](experiments/EXP-030.md).

EXP-032 · Retain disjoint fan runs. One deferred alpha run, at
most 64 vertices. Allow a matching solid single-stage fan to pass
only if padded, validated screen bounds miss every deferred fan.
Keep multi-stage fans as separate draws sharing bindings, preserving
PISSUE-036. See [measurements and remaining risks](experiments/EXP-032.md).

## EXP-034 · FEX translation size

**PASSED for StarLancer compilation cost.** On the S9, reducing the
limit from 300 to 64 saved about 79 ms of compilation over the
15-second Explorer replay with either lighting setting. The reduction
was 24.9% with light maps on and 26.9% off.

**FAILED as a general default.** Light-mapped flyby throughput was
48.51 → 48.37 guest/s. Cold compilation in the two synthetic cases
rose 92.7% and 42.1%. Keep 300 and retain the corrected profiler,
private test override and benchmarks from e328f82.
See [compilation savings](experiments/EXP-034.md#compilation-savings).

**DEFERRED** · Adaptive translation size remains untested. First
measure block reuse and the cost of recompiling frequently executed
code. Any trial should preserve the replay savings while checking
cold startup, warm execution, invalidation and frame pacing.

## EXP-035 · PASSED for repeat pipeline creation

Retain the private Android driver cache on android-perf-vulkan-cache.
[Three Explorer pairs per slot](experiments/EXP-035.md) reduced first
report creation time by 96.7% with light maps and 97.1% without.
The median worst presentation gap in the first second fell from
91.67 to 33.33 ms on slot 2 and 91.67 to 41.67 on slot 9.
No full launch timing inferred. Cache misses on the very first run
or after cache eviction remain possible.

The 60 FPS flyby target FAILED. No pipeline creation during 6–9 s.
Investigate the cost of switching existing pipelines and bindings
in a separate branch. Keep compilation and recurring work separate.

## EXP-036 and EXP-037 · Retain both draw changes

Skip duplicate bindings in actual command order at b84b886 and reuse
descriptor key capacity on lookups. The binding count fell by 63% in
the 6–9 s diagnostic. Matched synthetic BindTextures timings roughly
halved. The two changes together improved 6–9 s S9 guest throughput
6.3% with persistence off and 7.9% with it on. The isolated second
change has a much smaller replay delta. See [measurements](BENCHMARKS.md).
Monitor PISSUE-069 and descriptor misses. No generic pacing win or
60 FPS claim. Keep the existing default of persistent driver data.

## EXP-038 · Retain fused conversion for its CPU saving

From f46087d, use the same NEON load to retain full RGBA and
generate the RGB555 output and its comparison copy. Keep the
guest-visible writable readback. The original source and independent
scalar reference agree across the regression tests. The matched S9
6–9 s conversion median fell from 1.555 to 1.016 ms per frame in
StarLancer. FPS improvement is small, pacing mixed and the 60 FPS
gate remains open. See [measurements](experiments/EXP-038.md),
PISSUE-069 and PISSUE-071 before wider adoption.

## EXP-039 · Retain out-of-line block exits on the step 4 branch

Shared patch 0019 preserves block accounting, flags and resume PCs.
Six alternating S9 pairs per workload produced lower warm execution
time in all pairs for the budgeted cases, corroborated on the emulator.
The unlimited calls case was less consistent and its invalidated
S9 run was slower. No default cap, SMC, x87, scheduling or cache
change. The replay does not establish a general FPS improvement.
Keep the CPU saving and review independently of the 60 FPS gate.

## EXP-040 · PASSED for changing fan descriptors

Keep 80d95af on the review branch. Sharing vertex buffers across
multi-stage descriptor changes reduced commands on matched images
and time in all three alternating-map S9 pairs at both sizes.
The flyby improvement is inconclusive and the short layer low
slipped. No weaker bounds, topology conversion or larger buffers.
Overlap remains a barrier. [Evidence](experiments/EXP-040.md).
Before claiming a gameplay gain, recheck layer misses and live combat.
