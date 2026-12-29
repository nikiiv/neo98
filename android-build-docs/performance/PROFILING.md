# Combat capture

Use [direct launch](../../platform/android/README.md#fullscreen-games)
with 60 Hz guest retrace, measurement enabled and FPS overlay enabled in saved Video preferences.
Measure only controllable cockpit with visible countdown. Exclude loading,
cinematics and menu. Capture a HUD before and after each window. Separate
uptime-based presentation timestamps from logcat wall time. Use the PID's
MachineActivity buffer layer and deduplicate actual present times.
Track screen mode in every sample. Recheck thermal state between rounds.

## EXP-001

Set ANDROID_SERIAL and put platform-tools on PATH. Use a closed disposable
tablet installation in Documents. Back up files/launch and the INI first.
On this installation Device=1, Windowed=0. Change Xres/Yres only while
closed. Keep Windows at 1280×1024, FPS on, 60 Hz and the APK fixed.
From the English title choose Instant Action. At selection run
`python3 -B platform/android/combat.py LABEL` or use --elapsed for the
already elapsed seconds. Space with Left, Down, Right, Up for 460 ms each
second, then coast a second, repeated six times. Review both cockpit shots,
layer overlap, temperature, mode and input.log. Reject unexpected focus,
mixed modes, missing HUD, a stall in telemetry or additional manual input.
Wait for title or use Restart. Record mission start method and work/frame.

`python3 -B platform/android/combat_summary.py build/android/perf/B1024-a`
reads monotonic logcat and /proc/uptime with the screen kept awake.
Start 2 s into telemetry (~75 s after selection) for 30 s. Use full samples
inside this interval for counter deltas. One layer interval is the gap
between consecutive unique valid column-two timestamps. 120 Hz physical
periods alternate 16.67 and 25 ms when 60 Hz pacing is missed. Counters
include uploads, passes and more than a single frame of work in some windows.
The GPU driver exposes gpubusy but denies gpuclk on this tablet.
Raw directories have a thermal snapshot, buffered thread stat, CPU clocks,
RSS, KGSL and SurfaceFlinger data. Read top CPU threads by PID and TID.
Process ticks are 100 Hz on this device. Separate forced cooling from active play.

## Fixed workload

First use stage_summary.py to calibrate from a diagnostic trace with
-Ptimings. Use a matching Profile without timing for offscreen results.
Set ANDROID_SERIAL for a single authorized device. Pass the library path
from its CMake command database and a fresh label per run.

```sh
python3 -B platform/android/renderer_bench.py "$LIB" readControl --mixed
python3 -B platform/android/renderer_bench.py "$LIB" writeControl --writable
python3 -B platform/android/renderer_summary.py build/android/perf/readControl build/android/perf/writeControl
```

Every new folder contains three independent processes. The paired manual
sequence in EXP-009 balances process order more closely. Check thermal
state, device logs and Build ID, retain all trials. Use the same mode for
both builds when judging an optimization. Inspect the 24 and 96 pixel
footprints separately and stratify flights by recent draws and primitives.
The light, medium and heavy fixtures measure command and fill sensitivity.
An enemy count or projectile count cannot be reconstructed from them.
The writable variant permits changes without emulating specific edits.
