# S9 performance handoff

## Current state · neo98-android

The [Android handoff](../handoffs/CURRENT.md) records the fast-forward
of neo98-android to android-perf-intro at ba861b9. Continue from neo98-android.

PERF-039 PASSED locally. Use [synthetic tests](experiments/EXP-042.md)
for recurring verification. CI needs no private replay or device.

PERF-038 PASSED. Step 7 is on origin/android-perf-intro at 234b344.
System settings and Machine power controls reached origin/android-perf-intro
at f7d94c2. [EXP-041](experiments/EXP-041.md) records all
18 settings, restart, safe mode and shutdown. The S9 now runs the [pressed tabs](../execution/TRACKER.md#pressed-menu-tabs--passed-locally) build after
[controller navigation verification](../execution/TRACKER.md#controller-navigation--passed-locally).
See the [current handoff](../handoffs/CURRENT.md) for the installed private build. Rebuild FEX with patch 0020 when switching
revisions. Preserve the private snapshots and shared installation.
Wait for review before starting another optimization.

## Previous state · android-perf-vulkan-batching

PERF-037 PASSED for descriptor changes. Step 4 fast-forwarded into
android-perf-intro at b82e630 and local android-perf-fex-execution
deleted. Step 7 commit 80d95af remains on its own branch. No push.
Stop for review. [EXP-040](experiments/EXP-040.md) and [results](BENCHMARKS.md#exp-040--vulkan-fan-descriptors).
Actual pipeline changes fell 6.4%. S9 alternating-map synthetic
21–23% faster. Plain flyby 52.55 → 52.85 guest FPS with mixed
direction by triplet. Layer low 40.00 → 37.14. PISSUE-069 open.
If proceeding, isolate missed latches or independent work before the
writable lock. Keep all overlap guards.

S9 at handoff PID 28087 paused in cockpit on slot 2 via Explorer
(20261229-170741-00), 1280×1024, Lmaps=1, FEX 300, Adreno 740, FPS on,
pipeline persistence off. Use build/android/perf/state25/exp40/B/cache.apk
and B/cache.layout together. Check live state before use. Verify shutdown
by session ended flags=1 code=0 and absent PID, see PISSUE-070. Continue
to exclude slot 9. Protected file checks passed.

## Previous state · android-perf-fex-execution

PERF-036 PASSED for warm CPU workloads. Stop for owner review after
roadmap step 4. Branch base 0295642, instrumentation 86b32a6 and
shared FEX patch 0019. [EXP-039](experiments/EXP-039.md) and
[results](BENCHMARKS.md#exp-039--fex-block-exits). Budgeted warm
synthetics 33–41% less time. Some cold and invalidation cases were
slower. No reliable game FPS or pacing gain. Keep the 300 instruction
limit, 256-block checks and full guest protection.

S9 at handoff PID 2382 paused at the cockpit after slot 2 via Explorer
(20261229-170741-00), 1280×1024, Lmaps=1, FEX 300, Adreno 740, FPS on,
pipeline persistence off. Use build/android/perf/state25/exp39/B/cache.apk
and B/cache.layout together. The final/ rebuild has a different embedded
revision and layout ID. Verify live state first. The protected public
and snapshot files matched. Continue to exclude slot 9. If approved,
try roadmap 7 on its own branch and record PISSUE-069 on every run.

## Previous state · android-perf-intro

Step 3 landed at e46d75f. Local merge ac0dea6 adds origin/neo98-android
3448341. See [PERF-035](TRACKER.md#perf-035--passed--installer-integration)
and [installer checks](../execution/TRACKER.md#android-installer-and-performance-integration).
The S9 was untouched during integration. The process details below are
historical. Check live device state before any new run.

The new pair is build/android/perf/merge3448341/final/state/cache.apk
and cache.layout. The packaged runtime and layout matched step 3 exactly.
Recheck the layout on any rebuild. Use only Explorer slot 2 with light maps
on. No new S9 timing data. Stop before step 4.

## Previous state · android-perf-vulkan-readback

Stop after step 3 for review. Local d5f7f32 on f46087d, see
[EXP-038](experiments/EXP-038.md). Installed plain S9 APK and layout
in build/android/perf/state25/exp38/final/cache.*. PID 10252 paused
in Explorer slot 2, 1280×1024, Lmaps=1, FEX 300, Adreno 740 and
persistent cache off per owner setting. Both snapshot manifests and
public installation checks matched. Only benchmark slot 2.

Convert and retain fell 1.555 → 1.016 ms in the timed 6–9 s interval.
Six plain restores per arm with caching off showed 52.27 → 52.53
guest/s and layer low 40 → 37.14. Small rate gain, mixed pacing.
PISSUE-069 remains open. PISSUE-071 records one unexplained return
to Explorer on a diagnostic build. Three longer diagnostic repeats
and all six plain candidate runs stayed in game. If seen again,
capture guest exit status and exception history. No 60 FPS claim.
The guest still requires a writable readback. Avoid dropping the
fence or relying on stale pixels. Use the matched layout per APK.

## Previous state · android-perf-vulkan-bindings (merged and pushed at f46087d)

Stop for owner review after roadmap step 2. Branch from f98ed16,
b84b886 binding reuse, 483245a descriptor key storage, then Video
preference. At the 19:02 follow-up the owner had restored slot 2
with persistence off. PID 19819 loaded zero bytes. Left the session
untouched. The enabled state below describes the earlier handoff.
[EXP-037](experiments/EXP-037.md) includes
the APK digest and full comparison. S9 PID 17617 paused in slot 2,
Explorer, 1280×1024, Lmaps=1, FEX 300. The default **Video →
Persistent Vulkan pipeline cache** is enabled again. No marker.
Final restore loaded and saved 68,432 bytes. Both Explorer snapshots
and public file checks passed. Continue to exclude slot 9.

Use build/android/perf/state25/exp36/UI/cache.apk with UI/cache.layout.
A1–3, B1–3 and C1–4 are warm. Ac1–4 and Cc1–3 disabled persistence.
Cold 6–9 s guest rate 48.48 → 51.52 with no pipeline creation. Warm
48.55 → 52.40. Layer low remained 40 in this window. Check PISSUE-069
before claiming improved pacing. The 60 FPS gate remains open.
Use [profiling instructions](PROFILING.md) for the cache checks.

## Previous state · android-perf-vulkan-cache (merged at f98ed16)

[EXP-035](experiments/EXP-035.md) · 1da1037 on S9, PID 26494
paused in Explorer slot 2, 1280×1024, Lmaps=1, FEX 300. Use
build/android/perf/state25/exp35/final/cache.apk with final/cache.layout.
The main three-pair measurements are one directory above final/.
Use final/ for the four confirmation runs after PISSUE-068.
Both Explorer snapshots and the public installation checks matched.
Private cache/neo98-vulkan.bin is disposable. No cold-pipelines marker
is active. The app saved 68,432 bytes at pause. The prior PISSUE-067
desktop focus issue recurred when exiting the game before deployment.

First-second creation saved roughly 96 ms on slot 2 and 80 ms on
slot 9. There were zero pipeline creations in all 6–9 s windows.
The 60 FPS flyby goal remains open. Stop for owner review. Future
work on switching and binding already-created pipelines belongs on
another branch. Use warm caches in both arms. Use only Explorer slot 2
(20261229-170741-00, Lmaps=1) for tuning and benchmarks. Stop all
light-maps-off tests until the owner requests them again. Preserve
slot 9 and its results. Keep the EXP-033 launch mode and ID checks.

## Previous state · android-perf-fex-jit

[EXP-034](experiments/EXP-034.md) · S9 paused in Explorer slot 2,
PID 7657, Lmaps=1, FEX 300, 1280×1024. Use exp34/final/jit.apk and
the matching jit.layout. Saved states and base verified. The private
fex-maxinst file contains 300. Keep 300. The 64 trial saved compile
time but failed to raise light-mapped flyby FPS. PISSUE-066 invalidates
earlier stage compile estimates. Measure from FEX totals or the fixed
timing build. See PISSUE-067 before shutting down through the shell.
Stop here for owner review. Future Vulkan preparation experiments go
on a separate branch. Tune with 2, benchmark 2 and 9.

## Previous state · android-perf-intro

[EXP-033](experiments/EXP-033.md) · 221fc2a deployed to S9.
Explorer slots 2 on and 9 off verified. S9 handed back paused in 2.
Use EXP-033 controls, 48.32/53.54 guest/s at 5–9 s. Confirm the
tablet is available before restarting. No device-independent backup
of the new pair was taken.
New desktop lab at files/state-lab, old direct lab at files/state-lab-original33.
Both INIs verified at 1280×1024 with Lmaps=1. Use exp33/s9-after
for public checks and exp33/explorer.apk with explorer.layout.
See EXP-033 before switching labs. Check save IDs before replay.

## Prior direct-launch sessions

[EXP-032](experiments/EXP-032.md) · Disjoint fan runs retained.
S9 was paused in slot 1 on dual32, Lmaps=1. All six saves verified.
See [EXP-031](experiments/EXP-031.md) for the shader investigation.
Slots 1/10 now reach 49.54/49.79 guest/s in the flyby with fewer
pipeline switches. No new pipelines in 5–9 s. Check indexed controls
(PISSUE-065) with matched clocks. Profile FEX compilation and native
binding preparation separately before more changes. Preserve original
multi-stage topology and pixel order. Keep mounts clear for replay.
Save states > Load 1 restores Lmaps=1. Load 10 restores Lmaps=0.
Verified the slot 10 archive against S9 including a second stream
digest. See EXP-029 for IDs and comparison windows. Use the
[slot build](experiments/EXP-028.md) and check device availability
before restarting a live session. Approved Mac backups under ignored
build/android/perf/state25/private, directory mode 0700. Keep private.
No uninstallation, no replacing the base installation. Private folder
files/state-lab belongs to org.neo98.android. The usual files/launch
still says desktop. No shared configuration changes. See
[replay procedure](PROFILING.md#exp-024) before touching the device.
Use the exact tested APK and layout. Never uninstall or clear app data.
Direct-launch APK and layout are build/android/perf/state25/dual32.*.
Use strip30.* for the EXP-030 particle-only control.
Use media28.* in that directory for the pre-batching control.
Control files are build/android/perf/state24/tested.*.
Restore ordinary Debug only when the user has finished testing,
using the ordinary Debug APK built from the optimized revision.
That hides the lab and leaves the private state files in place.

PERF-018/019 · PASSED for this replay. See EXP-025 and EXP-026.
PERF-021 · See [EXP-027](experiments/EXP-027.md) and PISSUE-052–054.
Do not test Lmaps by editing an INI under a running snapshot.
Use fresh processes. No change to rendering defaults. Read logs under
state25/L1–3 for the saved dip and Off1–3, On1–3 for Instant Action.
The second texture stage is active. Repeated positions are not proof
of redundant draws. Preserve blend, depth, texture and readback semantics.

PERF-020 · TODO. Separate GPU execution from fence/scheduling
and quantify redundant state transitions at 5–9 and 14–16 seconds.
Use matched work counts and confirm on a separate combat route.
Layer timestamps include repeats. Exact unique pixels unverified.
[EXP-023](experiments/EXP-023.md) kept. 86.5% lower scale time in
the fixed scene. Check PISSUE-040 in heavier gameplay.

[EXP-022](experiments/EXP-022.md) isolated projected fill on the S9.
Same 156 commands, alpha-on GPU 1.327→4.146 ms for an additional
7.99 screens of geometry. No equivalent live area measurement yet.
S9 guest exited before offscreen work. No APK replacement.

Keep cf27468 batching and [EXP-021](experiments/EXP-021.md) polling.
After EXP-021 S9 was left at Windows 98 desktop with the FPS overlay enabled. Normal
Debug phase21.apk, checksum verified after launch. No timers or
temporary selector. Test evidence is in phase21t.apk runs W21a–c.
Use mixed steering labels on all EXP-019 to EXP-021 combat samples.
Manual and injected steering occurred together. Enemy spawns and
nebula exposure varied. PISSUE-038 needs coverage telemetry.
Median 54.30 changed posts/s over the dense samples and 57.95/s
over the full windows. Five-minute and thermal acceptance incomplete.
Do not install poll20.apk. History and local artifacts below.

## Active workload · android-perf-intro

Test 1280×1024 combat with movement and firing via Explorer on SM-X910.
Follow [PROFILING](PROFILING.md) and [dense results](reports/DENSE.md).
Compare work ranges and changed serials. The user sees the drop when
turning toward enemies. Do not equate any fixed elapsed second with
a fixed number of ships. Preserve ordinary desktop selector and FPS
preference. Exit a round with Esc → Leave, Quit the game, then shut
down Windows from Start before deployment. No force-stop.

## Earlier intro comparison

Use the first **47 seconds** after pressing Instant Action at 1280×1024
with no further input. Keep the FPS overlay visible. Full results in
[BENCHMARKS](BENCHMARKS.md), updated protocol in [PROFILING](PROFILING.md).
The final eight seconds from EXP-011 have been removed from all comparisons.
Use --seconds 55 only to reproduce that historical report. Combat acceptance,
five minutes of play and thermal stability remain open.

* Parent e451996. Analysis commit 90f6d8c. [EXP-012](experiments/EXP-012.md)
  avoids restoring color before a full-target overwrite. Retain the renderer
  candidate on the performance branch. Median displayed 49.23→58.57,
  1% lows 24.62→26.88. No readback removed. Rebuild consumers of
  Gpu::Backend together.
* [EXP-013](experiments/EXP-013.md) failed its incremental FPS gate.
  Budget change reverted. Keep 256-block FEX clock checks. Review
  [FEX notes](research/FEX.md) before further translation work.
* Private build/android/perf has control APKs baseline.apk (c03de55)
  and intro-current.apk (0c4cc7a runtime), v12.apk (comparison),
  v12g.apk (guarded candidate), vf13.apk (rejected experiment).
  IA-A[234], IA-B[123], C12a, V12[abc] and F13[abc] are untimed runs.
  D12b, DF13 and DV12g are instrumented. D12 is excluded (PISSUE-014).
  Synthetic pairs s12-writable and s12-clear require --1280.

## Resume

1. Check device, stopped PID, launch selector, controls, INI and current
   package afresh. Preserve owner changes and guest writes. Never commit
   private logs, copied apps, screenshots or the separate CONTEXT.md.
   Recheck base.apk hash after process start.
2. Investigate PISSUE-018. Compare guest HalPresents at Flip, USER frame
   serial, presenter picks and completed layer events. Retain desktop,
   cursor, GDI, direct writes and overlay changes. Record p95, p99 and
   low 1% across three equal windows. Attribute actual displayed repeats
   before claiming unique FPS. Avoid adding stage totals across threads.
3. Re-run the heavier synthetic workloads before larger graphics changes.
   Read [ownership](experiments/EXP-008.md), [locks](reports/LOCKS.md)
   and [pipeline](research/PIPELINE.md). Still need Linux hardware, Mac
   default-device Metal check (PISSUE-017), full input, sound, desktop,
   game, DOS and warmed stability checks before production acceptance.

## Device after final check

V12g exited from the title normally. Restored baseline.apk and verified
its installed digest, the desktop selector, unchanged 1280×1024 INI and
stable controls and registry hashes across replacement. The candidate
remains local, with normal game writes preserved on the tablet. Do not
assume the user is still on the same APK next session.

## PERF-010 · [Native DirectX](native-directx/HANDOFF.md)

EXP-014 measured about 0.265 ms/frame of executing Microsoft graphics
translations in the S9 intro. No runtime replacement. [EXP-015](experiments/EXP-015.md)
reduced DP2 cost. Keep the span fix on the branch. Before any new bridge,
review EXP-016, an isolated x86 SDK comparison.

EXP-016 finished. [Controlled results](native-directx/CONTROL.md).
Both previous APKs and selectors restored. No shipped provider override.
Retain shared packed depth correction. Next correlate actual display
with changed posts (PISSUE-018) before evaluating further FPS changes.

## Desktop launch investigation · PERF-011

The previous intro protocol used a direct executable. On 20328b1 the
same package via Explorer measured only 47.38 median layer/s, compared
with 58.32 directly. Use [EXP-017](experiments/EXP-017.md) and
[desktop protocol](PROFILING.md) when reproducing. Check guest child
presents and post rate separately. The control is repro17/control.apk.
The installation's saved selector remains desktop.

EXP-017 committed as 01b820f. Keep [EXP-018](experiments/EXP-018.md)
on the performance branch. At EXP-018 the S9 was left on deadline18.apk, launched via
normal desktop selector after clean Windows shutdown. SHA256 confirmed
after launch. FPS overlay preference unchanged. Windows shortcut tests
are the priority. Use --overlay to check for sub-50 readings and retain
direct tests separately. Three normal returns to Explorer. PISSUE-018
and combat acceptance remain open.

PERF-013 PASSED for renderer throughput. See [EXP-019](experiments/EXP-019.md).
S9 desktop control APK deadline18.apk, selector desktop. No change to
game settings or original installation. Keep combat and intro separate.

Use stage19.apk or stage19t.apk (instrumented) for the guarded
renderer. PISSUE-018 remains material. Private build/android/perf holds
G19a–c, C19a–c, guarded19 and paired19. Do not deploy the obsolete
batch19, list19 or cycle19 candidates.

EXP-019 runtime committed as cf27468. PERF-014 tests P20a–c via
poll20t.apk. The rejected experiment is preserved in the private
poll20.diff under build/android/perf. G19abc are the controls.

P20 did not meet its dense pacing criterion. PERF-014 continues with
EXP-021 on cf27468, local phase21.apk and phase21t.apk. Reuse W21abc
logs and screenshots. Do not select by FPS.
