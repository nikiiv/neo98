# S9 performance handoff

The last direct launch R1280-A quit cleanly from the title. Reinstalled
the original tablet APK over the stopped profile build and verified its
SHA-256 against baseline.apk. Desktop selector and original INI both
matched byte for byte. Verified controls preferences and registry digest
around install. Guest-generated writes are retained. The final offscreen
tests used isolated shell directories with no activity or guest. Probe cleanup
completed. FPS overlay was enabled across all guest controls. Prior
experimental APKs are private inside build/android/perf. Leave the owner's
separate untracked context file alone.

## Resume

1. Read [measurements](BENCHMARKS.md), [ownership](experiments/EXP-008.md),
   [synthetic lock results](reports/LOCKS.md) and [stage ranking](research/PIPELINE.md).
   Runtime parent eeec037, first data commit aa5b9d7. Use git log on
   platform/android/performance.h for the read attribution commit. Scripts
   and synthetic assets are public. Keep proprietary inputs, raw HUD shots,
   device configuration and APKs private.
2. Run --writable for light, middle and heavy sweeps on S9. Use --mixed
   for read-only control. Confirm actual buffer rotation, pre-Begin CPU edits,
   render target dimensions, lock rectangles, target decoding, RestoreFull,
   upload and texture hazards on a timed build. Prefer anonymized histograms.
   Measure dither retention inside its enclosing conversion scope. Preserve
   guest-visible RGB, lock discipline and partial CPU updates.
3. Recheck a higher draw rate on a live diagnostic. Capture extra windows
   when sustained draws exceed 800/frame. The 1300 fixture is a stress case.
   FPS depends on the encounter. Record weapon state, overlays, mode and
   draw volume. Establish per-serial screen evidence and worker-exclusive
   CPU time before a major presenter change. Keep read attribution enabled
   only on the diagnostic Profile variant.
4. Production acceptance is open. Complete encounter-matched A/B with at
   least three trials each, 300 s at fixed target size, thermal soak, input,
   sound, x86 apps, DOS, Glide, desktop and relaunch. Separate Linux hardware
   is needed for Linux Vulkan tests. Check S9 focus and guest PID before
   any action. Save the current tablet selector, settings and INI afresh
   before another session. Use the Android renderer controls on a stopped
   installation.

No speed variant retained. Deferred and rejected paths are logged in
[decisions](OPTIMIZATIONS.md). The branch has local commits only.

## Fixed introduction

[EXP-011](experiments/EXP-011.md) compared the last pushed control with the
retained runtime at 1280×1024. Keep this FPS window separate from combat.
A4 ended normally. The redundant final reinstallation timed out. The control
was already installed for A4. Rechecked its SHA-256, desktop selector and
exact original game INI on the stopped S9.
