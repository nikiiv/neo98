# Baseline

S9 Ultra SM-X910, Android 16, ARM64. The Vulkan log identifies Adreno 740.
Branch neo98-android, c03de55. The installed package digest matched the
local debug output before any rebuild. Saved as build/android/perf/baseline.apk.
Original launch selector desktop. Verified Device=1, Windowed=0, 1280×1024
on the tablet's shared installation before direct launch. Original selector
and game INI saved alongside the APK. No host drive writes.

The [historical rounds](../execution/TRACKER.md#galaxy-tab-s9-ultra--flight-resolutions)
used different APKs. 54.71 and 45.61 actual layer presentations/s are
references only. Verify each numerator from current combat.

APK SHA-256 `14794b107d1e0d4c9fbd47e167acebe398390eb7d0a4ae725d8b219a8870f647`.
The saved FPS setting wins over an empty overlay line. Preserve it for comparisons.
Do not mix the retained debug backend with renderer changes until a matched
control exists. P0 measurements are the baseline for subsequent variants.

## Matrix

See [B series](reports/COMBAT.md). Every resolution has three accepted
windows. Keep over-budget intervals in the distributions. All windows ended
with Android thermal status 0. No continuous-thermal assertion follows.
Startup and restart signatures vary. A common selector, DPI and preserved
journal are used. Proprietary input stays device-side. C1280-A onward is
the optimized profile control with frame pointers retained and no timers.
