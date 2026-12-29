# Combat capture

**Current benchmark scope after EXP-035.** Keep Lmaps=1 at 1280×1024.
For instructor replays compare control and candidate using Explorer
slot 2 (20261229-170741-00) for both. Light-maps-off testing is
DEFERRED. Earlier paired lighting protocols are historical.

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
4. Run `python3 -B platform/android/intro_summary.py --seconds 55 build/android/perf/IA-A[234]`
   and again with IA-B[123]. This uses unique valid actual-present timestamps
   (column two) in [guest button down, button down + 55 s). Compare median
   run averages. No incomplete interval normalization, control input or
   extrapolation from later seconds. A presentation may reuse an image.

## EXP-012 / EXP-013 · Separate pacing, guest and renderer measurements

Use the EXP-011 cold launch, title tap and history protocol. Verify the
installed package digest both before and after starting the new PID.
Use `intro_summary.py --details` with untimed folders. The layer count
now covers exactly 47 s from the same press. The last eight seconds of the old window are excluded for every build. Pass --seconds 55 only to reproduce older reports. Keep collecting past the endpoint to allow pending timestamps to settle. Frame gaps are between consecutive actual layer
timestamps within that window. Low 1% uses the reciprocal of the mean
of the slowest ceil(1%) gaps. A late interval exceeds 1000/60 + 0.1 ms.
Guest rates use complete sample deltas in that window. Do not equate
layer timestamps to distinct guest serials.

Build assembleProfile -Ptimings separately. Use
`python3 -B platform/android/stage_summary.py build/android/perf/D12b --intro`.
Only sum mutually exclusive scopes on one thread. In particular translated
includes nested host calls and callbacks. Full clears count clipped
rectangles. Restored counts successful RestoreFull calls. A gate counts
a visit to HandleSyscall. A budget exit is ExecuteThread returning with
NEO98Exit 1. Timed rates include measurement overhead.

For the synthetic pair build renderer_bench.cpp against a matching
libneo98.so. Use renderer_bench.py with --1280 --writable and --1280 --clear
in separate directories on an idle device, or interleave standalone
`renderbench writable --1280` and `renderbench clear --1280` with
LD_LIBRARY_PATH pointing to that library. Keep three trialN.txt files per
arm. Pass both directories and --1280 to renderer_summary.py. Check
the case set, changed pixels and final checksum before comparing medians.
The default sweep still expects 24 cells. Rebuild consumers of the
C++ backend interface when moving between these revisions.

## EXP-017 · Desktop launch regression

Keep the same game, overlay, guest refresh and 47 s protocol. Use the
desktop selector with measure, and open the game via the Windows shell.
The game must run as an Explorer child. Confirm mode=desktop at startup.
Use normal guest controls to exit a mission, quit to Explorer and verify
the original desktop stays responsive. Exit Windows normally to change
packages. A direct run must instead return to Android on game exit.

Save the PID-scoped log before the first exit gesture. A desktop log can
contain earlier clicks and other runs. The first uptime line of raw
identifies when the current test was armed. Require exactly one exclusive
click since that marker and keep both clock checks. Use 89 polls,
560 ms apart plus capture time. Check the observed layer history extends
past 47 s. Keep the final 8 s out of averages.

Use intro_summary.py --details to compare three quantities. Layer counts
actual SurfaceFlinger events. Posts uses summed displayed interval counts
and corresponds to the FPS overlay. Guest uses the DX counter delta and
includes Flip and primary Blt. Neither counter proves distinct content.
When a legacy desktop capture has Vulkan activity but no guest frames,
--details rejects it. Use the plain summary for layer metrics. Never
substitute readbacks for missing DX data.

Use --overlay with intro_summary.py for reported dips in the Android
FPS number. It prints min/median/max and counts samples rounded below
50 by the same integer calculation as frame_overlay.h. The sample
interval that straddles the press is excluded. Layer timing still uses
all 47 seconds. The DX and post counters may legitimately differ.

```sh
python3 -B platform/android/intro_summary.py --overlay build/android/perf/DESK17[abc]
python3 -B platform/android/intro_summary.py --overlay --details build/android/perf/FIX17[abc]
python3 -B platform/android/intro_summary.py --overlay --details build/android/perf/WAKE18[abc]
```

## EXP-019 · Compare like workloads

Use combat.py at Instant Action selection on S9 with the Explorer
desktop, 1280×1024×16 in game, 60 target, FPS enabled. Look at pre.png
and end.png. Steer and fire per the script. After capture press Esc
and select Leave, then Quit from the game title and return to Explorer.
Keep full logcat history for FEX and Adreno verification. Use fresh game
starts. Record both the whole 30 s layer sample and the subset of complete
log intervals with 1,150–1,550 input calls per guest update. This range
surrounds the original 1,250 observation and the busy plateau of C19a.
Inspect the blend and primitive rates for comparability. Do not select
by observed FPS or post-batch command count. Report seconds covered.

```sh
python3 -B platform/android/combat_summary.py build/android/perf/C19b
python3 -B platform/android/stage_summary.py build/android/perf/C19b --draw-band 1150 1550
```

The latter requires Profile with -Ptimings. Per-second rows cover the
entire window. The band affects totals only. Use draws for incoming
calls in work records, commands for emitted Vulkan draws. The cumulative
sample fields draws and merged add to the number of logical draws.
Serial changes posted are a proxy. The panel may still repeat frames.

For offscreen runs, close the guest. Set ANDROID_SERIAL, put adb on
PATH and retain each library with its AGP configuration/hash/obj/arm64-v8a
path suffix so the matching compile_commands.json is available.

```sh
p=build/android/perf
lib=Debug/685r3o1s/obj/arm64-v8a/libneo98.so
python3 -B platform/android/renderer_bench.py "$p/control19/$lib" paired19 --against "$p/list19/$lib" --dense --1280
python3 -B platform/android/renderer_summary.py "$p/paired19/control" "$p/paired19/candidate" --dense --1280
```

Use a fresh output name for repeats. Three pairs in AB, BA, AB order.
Each process warms 15 frames and measures 60 per cell including writable
synchronization. Reject incomplete case sets or different final surfaces.

With --draw-band on a combat capture, selected layer/s and low use
whole SurfaceFlinger gaps whose endpoints both fall within the same
contiguous selected span. Never bridge two disjoint stretches. Counts
are buffer presentations, including repeated content. Polling, logging
and lock/post latency prevent exact identity correlation at boundaries.
Inspect changed serials and replacement counts alongside this result.

## Manual steering and background effects

The tester reported additional steering during the EXP-019 through
EXP-021 sessions. Treat those game runs as mixed input. A scheduled
input.log does not establish a deterministic flight. Record the input
source and presence of manual intervention for every new run. Keep
manual flights separate from automation-only comparisons. A nebula
may correlate with higher effect coverage, though neither color nor
call count measures fill. Capture projected screen area, clipping,
blending and texture changes in the same interval for a closer match.
The present offscreen side sweep holds calls constant and changes
the covered area independently. Do not equate that to a particular
game effect.

## EXP-022

With the guest closed, set ANDROID_SERIAL and put adb on PATH.
Use the normal and NEO98_TIMINGS=ON Debug libraries from the same
source in their AGP obj/arm64-v8a directories. Use fresh labels.

```sh
python3 -B platform/android/renderer_bench.py "$normal" layers22 --coverage
python3 -B platform/android/renderer_bench.py "$timed" layers22t --coverage
python3 -B platform/android/coverage_summary.py build/android/perf/layers22 --timed build/android/perf/layers22t
```

This mode fixes 1280×1024. The summary requires all six layouts and
blend combinations with distinct final pixels and stable command counts.
Timed mode additionally checks work and GPU timer counts. Inspect
thermal snapshots and trial ranges before comparing.

## EXP-023

Compile platform/android/scale_bench.cpp with NDK r29
aarch64-linux-android35-clang++ -std=c++20 -O2 -Wall -Wextra -Werror
-static-libstdc++ -landroid -lmediandk. Run from unique adb shell
scratch space with guest stopped. Use --check for edge cases, --1280
for RAM, --window for actual Android queue. Each invocation repeats
the correctness checks. Repeat each mode three times with thermal
readings. For the live fixture follow native-directx/CONTROL.md
with only D16M.EXE, still hal 16 1280x1024 frames=600, profile timings,
60 Hz and overlay. Compare screenshots and complete interval counters.

## EXP-024

Use a standalone Debug build on a device with an existing Documents
installation, internal D, no CD and no running session. See the
[report](experiments/EXP-024.md) for private artifacts and limitations.
Install matching LLVM 21 opt and clang++ in the same directory.
Use the normal Android SDK, NDK, JDK and Gradle setup. Set OPT to
the absolute path of opt (Mac test used /opt/homebrew/opt/llvm@21/bin/opt).

```sh
export GRADLE_USER_HOME="$PWD/build/android/gradle-home"
gradle -p platform/android --offline --project-cache-dir "$PWD/build/android/cache" \
    assembleDebug -PstateOpt="$OPT"
# Use the actual variant key from this build's CMakeCache.txt.
v=Debug/5e71w3a5
b=build/android
python3 -B platform/android/machine_layout.py \
    "$b/native/$v/arm64-v8a/compile_commands.json" \
    "$b/app/intermediates/cxx/$v/obj/arm64-v8a/libneo98.so" "$b/runtime.layout"
```

Check the return code. Both guards must pass. The library build ID
is checked at runtime. Retain the APK, unstripped library and table
together. Never put a table or machine state in public storage.
Use a trusted local build only. Pick ANDROID_SERIAL explicitly.
For a NEW private lab only, set PROGRAM to the absolute Windows
executable path. Use the actual installed path in files/machine.path.
The device shell must be able to read the public hives. Stop if
any copy or comparison fails. This procedure never replaces a lab.

```sh
set -eu
a=org.neo98.android
l=files/state-lab
m=/storage/emulated/0/Documents/Neo98
test "$(adb shell run-as "$a" cat files/machine.path)" = "$m"
test -z "$(adb shell 'pidof org.neo98.android || true')"
test -n "$PROGRAM"
adb shell run-as "$a" mkdir "$l"
adb shell run-as "$a" mkdir -p "$l/C-Schicht/WINDOWS" "$l/D-Schicht"
for d in C.registry C/WINDOWS/SYSTEM.DAT C/WINDOWS/USER.DAT
do
    dest="$l/C-Schicht${d#C}"
    adb exec-out cat "$m/$d" | adb shell -T run-as "$a" tee "$dest" >/dev/null
    test "$(adb shell run-as "$a" sha256sum "$dest" | cut -d' ' -f1)" = \
         "$(adb shell sha256sum "$m/$d" | cut -d' ' -f1)"
done
printf '%s\n' "game.program = $PROGRAM" "game.source = $m" "drive.D = $m/D" |
    adb shell -T run-as "$a" tee "$l/settings.ini"
printf '%s\n' "$PROGRAM" "" 60 measure 1280x1024 fps |
    adb shell -T run-as "$a" tee "$l/launch"
echo manual | adb shell -T run-as "$a" tee "$l/request"
adb shell -T run-as "$a" tee "$l/runtime.layout" < "$b/runtime.layout" >/dev/null
adb exec-out run-as "$a" cat "$l/runtime.layout" | cmp "$b/runtime.layout" -
adb install -r "$b/app/outputs/apk/debug/Neo98-debug.apk"
```

On S9 use PROGRAM='C:\Program Files\Microsoft Games\StarLancer\Lancer.exe'.
Copy the installed game INI into the same relative path under
C-Schicht and adjust only that copy for 1280×1024 before launching.
Leave files/launch unchanged. Launch Neo98, start Instant Action,
open the menu with Back or three-finger tap just before the target
event. In Save states use Save N and wait for confirmation. Advance
past it, Load N and confirm a new PID, rebuilt=1, FEX, Vulkan, matching
guest frame progression and imagery. Store the selected state's exact
folder ID and protect the private lab from changes to the underlying
installation. App data removal destroys all these snapshots.

For automated AVD verification set PROGRAM='C:\D16M.EXE', put the
EXP-016 fixture into C-Schicht and use second launch line
"still hal 16 1280x1024 frames=240". Use request save for capture at
90 HAL presents. After normal exit change request to load and start
again. Expect a rebuilt process, 150 new readbacks and completed
frame 240. Restore request manual for menu testing. No automatic
capture is performed in manual mode.

## EXP-025

Run EXP-024 manual mode. Check the desired slot is occupied and note its ID.
Use Internal D: with E: empty. EXP-028 selects slot 1 by default.
Use an already running guest, closed overlay and the S9 landscape
layout. Confirm the button location before using the coordinate
script. Each run restarts the guest with a backup. No manual input.
Use a fresh folder in build/android/perf/state25 for every run.

```sh
set -e
mkdir "$run"
adb shell -T sh -s 1 < platform/android/replay_capture.sh > "$run/raw"
pid=$(head -1 "$run/raw" | cut -d= -f2)
adb logcat -v monotonic -d --pid="$pid" -s Neo98:I > "$run/guest.log"
python3 -B platform/android/replay_summary.py "$run"
python3 -B platform/android/replay_summary.py --start 5 --end 10 "$run"
```

Time boundaries are completed one-second reports after rebuilt=1.
Discard the first. Requested and actual elapsed times differ slightly.
Discard initial empty layer dumps only if later history reaches
back before the start. Reject missing endpoints and history gaps.
Use -Ptimings alongside -PstateOpt for matching diagnostics.
Regenerate the layout for each library. Verify machine, journal
and metadata hashes before and after the batch. Keep raw captures
and any approved machine backups private.

## EXP-027

Use EXP-024's state build with both -Ptimings and -PtextureTrace.
Build a fresh matching layout. This diagnostic hashes small transformed
fans, keeps local pointers for equality only and logs aggregate counts
once per Vulkan color download. It perturbs execution. Never use as a
release benchmark. Start the collector before the press and stream
logcat with -v monotonic filtered to the new PID and Neo98:I to avoid
ring-buffer loss. Keep the existing raw SurfaceFlinger history.

For replay, use replay_summary.py --start 5 --end 10. Divide textures
by the sum of guest_counts. For a fresh game launch use the private
manual lab with no boot override. Close the game before changing INI.
Verify the layer file and use intro_summary.py --details with the 47 s
window. Stage counts cover only complete guest intervals in this window.
Both parsers require every serial in (first readbacks, last readbacks].
A bound stage is evidence of a request. The ADD counter additionally
requires texture and current arguments. It cannot identify art assets.

## EXP-029

Use the EXP-028 slots build in manual mode with measurement logging,
Internal D:, empty E: and the menu closed. Record save IDs first.
Run slot order 1, 10, 10, 1, 1, 10. For each fresh run directory:

```sh
set -e
adb shell -T sh -s "$slot" 35 < platform/android/replay_capture.sh > "$run/raw"
pid=$(head -1 "$run/raw" | cut -d= -f2)
adb logcat -v monotonic -d --pid="$pid" -s Neo98:I > "$run/guest.log"
grep 'state probe rebuilt=1' "$run/guest.log"
current=$(adb shell run-as org.neo98.android find files/state-lab -maxdepth 2 -type f -name aktuell)
test -n "$current"
adb shell run-as org.neo98.android cat "$current"
for range in '5 9' '14 16' '4 19'; do
    set -- $range
    python3 -B platform/android/replay_summary.py --start "$1" --end "$2" "$run"
done
```

Check the returned ID against the intended one. The second argument
35 extends the ordinary 23 polls to include the recovery after the
second dip. The pause log check requires measurement logging. If
restart or coverage fails keep the failed attempt separate.
Report the median for each metric across valid runs. Use separate
replays for screenshots and for texture diagnostics.

## EXP-030

Set ANDROID_SERIAL for a single target with the guest stopped. Use two
NDK libraries built with the same options, keeping the AGP variant and
hash in the path as in state25/{control30,joined30}/Debug/5e71w3a5/obj/arm64-v8a/libneo98.so.
Use a fresh label per sweep.

```sh
python3 -B platform/android/renderer_bench.py "$control" "$label" --against "$candidate" --particles --1280
base=build/android/perf/$label
python3 -B platform/android/renderer_summary.py --1280 "$base/control" "$base/candidate"
grep '^width=' "$base/candidate/trial0.txt"
```

15 warmup and 60 measured frames per case. RGB555, dithering enabled,
1280×1024, full clear, 1,000 textured four-vertex strips with source
alpha and destination ONE. Writable sync per frame. Group 1 switches
textures every draw, 16 and 64 keep textures for longer runs. Expect
1,000, 125 and 94 commands respectively after joining at most 11 quads.
Check both sizes and all trials. Use the EXP-029 procedure separately
for S9 game replays. Avoid treating the synthetic fill as a calibrated
estimate of the pixels covered by game particles.

## EXP-031

Run the EXP-030 paired procedure with --flyby --1280 using the
plain state build as control and state build with -Ptimings as
candidate (no texture trace). Check NEO98_TIMINGS in the actual
CMakeCache. Debug needs -PstateOpt for the timing flag to apply.
Use python3 -B platform/android/flyby_summary.py build/android/perf/s9fly31.
Validate common images, command counts, warmup boundaries, timings
and switches. For diagnostic guest replays enable -PtextureTrace
as well. The area counters and caveats are in EXP-031.

## EXP-032

Use EXP-031 procedures with the second-run renderer. For independent
plain trials, pass --disjoint build/android/perf/s9fly32b to
flyby_summary.py alongside the original s9fly31 directory. Verify
the device is awake and unlocked again before running replays.
In diagnostic captures, pipeline_changes counts transitions on
input. textures.binds and textures.emitted_changes count actual
pipeline binds and changes within a color-download period, including
the first bind. Normalize by readbacks. dual_alpha and single_alpha
classify triangle fan draws with at least two active stages and
exactly one respectively. Stage count alone does not establish
whether each stage samples a bound texture.

## EXP-033

Use the EXP-029 protocol with the separate Explorer lab, build 221fc2a
and slot order 2, 9, 9, 2, 2, 9. Require program = desktop in each
zustand.ini. Check the archive's layered INI, never infer Lmaps from
the public drive. Verify the selected ID against the store’s `aktuell` marker
after each restart. Check the named saves' machine, metadata, journal
and INI hashes before and after the batch. Keep visual runs separate.

```sh
python3 -B platform/android/replay_summary.py --launch-mode desktop --start 5 --end 9 "$run"
python3 -B platform/android/replay_summary.py --launch-mode desktop --start 14 --end 16 "$run"
python3 -B platform/android/replay_summary.py --launch-mode desktop --start 4 --end 19 "$run"
```

Use --launch-mode direct for historical EXP-032 controls. Both paths
can print desktop=1280x1024x32. Require a single matching FEX startup
record. The launch field describes the session configuration. Check
snapshot provenance separately. Keep the two workflows distinct.

## EXP-034

Use EXP-033 with the FEX lab build. Change only the diagnostic limit
between restores, before the next process is created. The host already
supports NEO98_FEX_MAXINST. The private file is an Android test input,
never part of the public machine. Verify the FEX maxinst log against the
requested value for each new PID. Missing file uses the host default.

```sh
printf '%s\n' 64 | adb shell -T run-as org.neo98.android tee files/state-lab/fex-maxinst
# Replay with the EXP-033 script and collect the new PID's log.
python3 -B platform/android/replay_summary.py --launch-mode desktop --start 5 --end 9 "$run"
```

Return the lab to 300 after trials. The fex object contains counter
differences between complete sample boundaries. Subtract counts before
division. Compile time is FEXCore steady-clock time, inclusive of
scheduling during compilation. Compare cold startup, initial execution
and a later warm segment separately.

For the x86 control use the unstripped library of the same state-enabled
build. Require ANDROID_SERIAL, an idle device, and a fresh output label.

```sh
v=Debug/5e71w3a5
lib=build/android/app/intermediates/cxx/$v/obj/arm64-v8a/libneo98.so
python3 -B platform/android/fex_bench.py "$lib" s9fex34 --limit 64
```

This runs x86 code through the app library under the device shell.
It checks both results and translation activity. No guest drive or
renderer participates. Keep these numbers separate from APK results.

## EXP-035

For an idle ARM64 target set ANDROID_SERIAL and run the paired
offscreen workload against the exact AGP unstripped library. Supply a
new output label each time. The S9 manual equivalent used a different
file per pair with two successive invocations of renderbench pipeline.

```sh
v=Debug/5e71w3a5
lib=build/android/app/intermediates/cxx/$v/obj/arm64-v8a/libneo98.so
python3 -B platform/android/renderer_bench.py "$lib" cache35trial --pipeline
```

For S9 replays use the EXP-033 isolated Explorer lab and the matching
probe APK/layout. Keep trace=measure and FEX maxinst 300. Seed the
cache by loading 2 then 9 and pausing. The probe checks for
files/state-lab/cold-pipelines at process start. Create this empty
marker via run-as for C and move it aside for W before selecting Load.
Verify loaded=0 for C and loaded>0 for W. Follow the EXP-035 order.
With the menu closed, an occupied slot and an empty output directory
for the next trial, run from the worktree root.

```sh
adb shell -T sh -s "$slot" 35 <platform/android/replay_capture.sh >"$d/raw"
pid=$(head -1 "$d/raw" | cut -d= -f2)
adb logcat -v monotonic -v usec -d --pid="$pid" -s Neo98:I >"$d/guest.log"
python3 -B platform/android/replay_summary.py --launch-mode desktop --first-gap --start 5 --end 9 "$d"
```

Require the correct active snapshot ID and unchanged EXP-033 hashes.
Also evaluate 14–16 and 4–19. The pipeline section gives first report
totals, cumulative totals through end and the difference since start.
Use hits only with valid feedback. first_max_ms is the largest full
SurfaceFlinger gap between rebuild and report 1. It excludes time
before first presentation. Never count layer updates as unique images.
The Vulkan header-only host test builds with a C++20 compiler and
Vulkan include path. Run it in a writable scratch directory with
address and undefined behavior sanitizers enabled.

## EXP-036

Use the EXP-035 warm replay protocol for slot 2 only. The timing
variant adds -Ptimings to -PstateOpt. In measurement builds the
record_bindings scope counts actual binding groups after draw
batching, including deferred groups. The binding log counts Vulkan
commands emitted inside BindRun. Index-buffer binding is outside
this scope. Logical changes before batching remain in the work row.
The replay parser checks group counts against scope calls. Use
per_frame.bind_runs and per_frame.bind_commands and the ms object.

Use two unstripped timing libraries with the AGP directory structure
preserved, on an idle ARM64 device. For the original control with the
two new timers and all seven calls per run, use full. With both
libraries reusing bindings, substitute reused.

```sh
python3 -B platform/android/renderer_bench.py "$control" "$label" --against "$candidate" --flyby --1280
python3 -B platform/android/flyby_summary.py "build/android/perf/$label" --binding-control full
```

The same logical blend and texture changes can yield different actual
binding counts. In this fixed single-pass workload there is one vertex
buffer bind per emitted group and four initial dynamic commands. Each
alternating group changes pipeline, grouped passes need two pipeline
binds and fixed texture needs only one descriptor bind. Validate
these predictions against the log. Full control uses seven commands
per measured group by construction.

## EXP-037

Use Explorer slot 2 with light maps enabled. For a comparison that
isolates draw preparation, turn off **Video → Persistent Vulkan
pipeline cache** and start a fresh process for each restore. Check
that the restart notice clears and the checkbox stays off. For a
control predating the checkbox use the EXP-035 cold-pipelines
marker. Remove that marker before testing the switch. Record the
private cache file digest before and after the disabled runs.
Compare the same windows across arms, for example

```sh
python3 -B platform/android/replay_summary.py --launch-mode desktop \
  --pipeline-cache cold --start 6 --end 9 build/android/perf/state25/exp36/{Ac,Cc}{1,2,3}
```

The cache check requires a first-report loaded value of zero for
cold or a positive byte count for warm. A missing file also yields
zero. Independently confirm the preference and unchanged file.
Driver-internal caches and live-process reuse remain possible.
Re-enable the option and check the next fresh process accepts the
old data. Validate layer history separately for each interval.
Use the first three complete samples per metric and record all gaps.

## EXP-038

Keep the EXP-037 controls. The --binding-control reused flyby table
now includes convert. That stage includes preparing both retained
images and writing all pixels. From EXP-038 onward prepare_full only
times selecting and resizing storage. The former retain timer included
the separate copies. Do not compare the two as the same operation.

For alternating CPU trials, build with the same NDK ARM64 compiler,
--target and --sysroot as the host_vulkan.cpp compile command. Use the
original header from the performance branch tip before EXP-038.
The tools include directory resolves the original header's relative
gpu_backend.h include. The executable needs no guest files.

```sh
r=build/android/perf/state25/exp38
mkdir -p "$r"
git show f46087d:tools/host_surface_pixels.h > "$r/control_pixels.h"
"$CXX" --target="$target" --sysroot="$sysroot" -std=c++20 -O3 \
    -Itools -I"$r" -static-libstdc++ -Wall -Wextra -Werror \
    platform/android/readback_bench.cpp -o "$r/readbench"
d=$(adb shell mktemp -d /data/local/tmp/neo98-pixels.XXXXXXXX)
adb push "$r/readbench" "$d/"
adb shell "cd $d && chmod 700 readbench && ./readbench && ./readbench && ./readbench"
```

Check exit status and all three output lines. A mismatch aborts the
trial. Use an idle device, save results locally and remove only the
test executable and its empty temporary directory afterward. The
in-process test excludes GPU wait, Vulkan memory mapping and guest
execution. Use the plain replay for guest throughput.

## EXP-039

Follow the EXP-038 replay protocol. The ordinary state build uses
-PstateOpt. Add -Ptimings -PfexPc together for CPU attribution.
Regenerate the layout per build. The state probe registers host
dispatcher ranges from the FEX signal configuration and each emitted
translation through dx_probe.py. Guest addresses can overlap across
restored processes, so ignore image names. Do not compare module counts.
Use a fresh process, stable contexts and no code-cache turnover. Treat
any missing samples, ring loss or invalidation as requiring review.
Only the worker thread receives the CPU timer. For each whole second
multiply the worker CPU delta by the fraction of samples in the
respective ranges. Sum and divide by completed guest frames. The
remaining samples include native callbacks and compiler work. The
compile timer is elapsed time, not an additional CPU bucket.

```sh
python3 -B platform/android/replay_summary.py --launch-mode desktop \
  --pipeline-cache cold --start 6 --end 9 "$run"
python3 -B platform/android/fex_bench.py "$control" "$label" --against "$candidate"
```

For the shell workload use an idle device, explicit ANDROID_SERIAL
and a fresh label. Supply state-enabled unstripped libraries. The first
must retain the AGP Debug/variant/obj/arm64-v8a/libneo98.so suffix for
NDK lookup. Keep the same variant database when archiving a control.
Six pairs alternate order. No game files involved. At 300 guest
instructions per translation compare free, budget (256 blocks) and
single (one block) traces, including exit addresses and return values.
The separate long test raises the synthetic process cap to 4,000
to stress the ARM64 branch range and checks guest recovery at a
protected store. Never apply this stress cap to the application.
