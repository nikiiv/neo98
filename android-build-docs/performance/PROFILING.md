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

## EXP-011 · 55 s Instant Action FPS

Launch from a stopped process with the measured selector, FPS overlay enabled,
60 Hz guest and 1280×1024 desktop. Set the current guest's full-screen Vulkan
game setting to 1280×1024. Click once on Instant Action at the English title.
Do not skip the sequence or pilot the ship. Keep the FPS counter visible.
After the measurement exit normally. Save the private data in an unused
build/android/perf/IA-* folder.

1. Find the PID and its MachineActivity buffer name with dumpsys SurfaceFlinger
   --list. Begin with /proc/uptime and one dumpsys SurfaceFlinger --latency
   dump scoped to that full buffer name. Use the same device shell throughout.
2. On this S9 the initial relative moves from 1450,700 have deltas (−31,798)
   and (−24,145), each lasting 420 ms. Confirm the pointer over Instant Action.
   The final tap at 1450,700 is injected between the initial layer history and
   the next uptime stamp. Record those dumps and another 101 uptime/history
   polls with 560 ms sleeps in raw. Keep the tablet awake. Polling extends
   past the endpoint to allow SurfaceFlinger to retire pending buffers.
3. Before any further input export the main log filtered to the new PID and
   app tag via logcat -v monotonic -d --pid=PID to guest.log. Check thermal
   state, PID, game mode, Vulkan, overlay and click location each round.
   Allow exactly one guest left-button press. Mode transition is included.
4. Run `python3 -B platform/android/intro_summary.py build/android/perf/IA-A[234]`
   and again with IA-B[123]. This uses unique valid actual-present timestamps
   (column two) in [guest button down, button down + 55 s). Compare median
   run averages. No incomplete interval normalization, control input or
   extrapolation from later seconds. A presentation may reuse an image.
