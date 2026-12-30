# Execution tracker

## Settings guides · PASSED locally

2026-12-30 against f49ba4c. Checked both [settings guides](../README.md#settings)
against MachinePanel and SystemOption for five tab names, eight page names
and 18 System controls. Verified local link targets, heading anchors and
source line references. The project index, Android build README and handoff
require both guides to be maintained together.

## Pressed menu tabs · PASSED locally

2026-12-30 from 9bb996e. Replaced blue selection on both navigation
rows with raised inactive buttons and pressed active buttons. The
[API 36 synthetic test](SMOKE.md#synthetic-menu-test) passed. It samples
opposing horizontal and vertical edges, checks bold selection and
checks the separate focus ring. Reviewed Operations, Drives and System.
The private APK passed installer checks and matched the S9 runtime layout.
Shut down Windows normally, updated the APK, verified the package digest
and reopened the menu on the desktop. Shared journal, hives, game INI
and both saved snapshot checks matched before and after installation.
See build/android/perf/state25/nav-pressed/s9-operations.png.

## Flat menu tabs · PASSED locally

2026-12-30 from 876c8a1. Replaced the raised selection with dark blue
main tabs and lighter blue pages. The dotted white ring remains exclusive
to the focused control. The API 36 emulator panel suite passed with
new checks for flat fills, relative luminance and selection when changing
pages. The private APK passed installer checks and the runtime layout
matched the S9. After normal Windows shutdown, installed with adb install
-r and verified the package digest. On the S9, injected right twice
then left twice. Checked s9-operations.png, s9-drives.png and
s9-restored.png in build/android/perf/state25/nav-blue. The Machine
tab stayed dark while the lighter selection followed the open page.
Shared journal, hives, game INI and both saved snapshot checks passed.

## Controller navigation · PASSED locally

2026-12-30 on android-perf-system-settings, starting from ae273c6.
A68–A70 in the [issue tracker](../issues/ISSUES.md) cover the old
double highlight, initial focus and the test window transition.
MachinePanel now separates selected pages from command focus. Gamepad
repeats vertical movement for buttons and HAT axes after 400 ms at
100 ms intervals. No guest-side changes.

The [isolated menu test](SMOKE.md#synthetic-menu-test) passed three
consecutive runs on the API 36 ARM64 emulator. Each returned PANEL PASS
and result -1. Logs in build/android/synthetic/nav-{1,2,3}.log.
Reviewed nine renders under build/android/panel-test/results. Operations
has a single navy Restart control, Scrolled shows the last Video option,
Adjust shows pending 13% with arrows, Slots highlights Load 4 after
skipping two unavailable loads and Confirm defaults to Cancel.

Debug, timed Profile, unsigned Release and the private build passed
installer checks. Private layout matched exp43/B byte for byte, with
965 variables and zero missing rules. See the [handoff](../handoffs/CURRENT.md).
Hosted CI and physical button input were outside the synthetic run.

S9 follow-up · PASSED for injected navigation on 5148f25. Updated the
idle SM-X910, verified installed APK and layout, launched the 1280 × 1024
desktop and opened the panel with Back. Injected Android keyboard events
including DPAD directions and BUTTON_R1/L1. Inspected s9-*.png under
build/android/perf/state25/nav-review. Drives → Gaming → Machine
restored Choose folder on Drives. Editing the left dead zone showed
13% and Esc restored 12%. Selected Load 2 without activating it. Left
Machine → Operations with only Restart focused. Windows stayed on the
desktop. The shared journal, hives, game INI and both saved Explorer
snapshot checks matched before and after. The Xbox Wireless Controller
was connected in Flight Stick mode. Physical button feel remains for
user review.

## Synthetic Android menus · PASSED locally

From 4190a4d, android-perf-system-settings. MachinePanel groups
Operations, Input, Drives and View. Gaming opens on Gamepad with DOS
alongside it. Save states remains a separate tab in lab builds.

The [fixture](SMOKE.md#synthetic-menu-test) passed on the API 36 ARM64
Pixel 6 emulator with and without synthetic slot metadata. Tested
restart and safe mode confirmations, report, pause/resume, shutdown,
mouse capture and release, shortcut, both key commands, mounted and
empty D:/E: controls, keyboard and shoulder-button navigation, both
controller profiles, Network, the View and DOS placeholders, all ten slots
and all 18 System switches. Cross-page restart remained available.
The test asserts command delivery and renders the real dialog without
a Windows worker. Inspected Operations, Input, Drives, Gaming and System
in build/android/panel-test/results. See A65–A67.

Ordinary Debug, timed Profile, unsigned Release and the plain private
APK passed installer checks. Layout classified 965 variables with zero
missing rules. S9 app was idle. Installed the matching APK and layout,
compared both on-device, and verified the previously recorded shared
journal, hives, game INI, both Explorer snapshots, launch and cache
digests. Left the app closed. No guest launch or gameplay test.
GitHub Actions execution remains TODO until a push.

## S9 performance

[PERF-038](../performance/experiments/EXP-041.md) · PASSED on the S9.
Verified both states of 18 System switches and the Machine power commands.

[PERF-001 onward](../performance/TRACKER.md) tracks steady combat separately from port acceptance.
[Writable lock study](../performance/experiments/EXP-008.md) identified the guest synchronization that makes color CPU-visible. See [fixed controls](../performance/reports/LOCKS.md).

Use one row per [plan stage](../planning/PLAN.md). Use TODO, IN PROGRESS, BLOCKED, PASSED, FAILED or DEFERRED. Link the run record for a verified result. A skipped fixture remains unverified.

| ID | Stage | Mac emulator | Linux build + remote emulator | Physical device | Issue |
| --- | --- | --- | --- | --- | --- |
| 0 | Environment | [PASSED](SMOKE.md) | BLOCKED | [PASSED](#usb) | A01 |
| 1 | APK and desktop regressions | [PASSED](#2026-12-27--stage-1) | BLOCKED | [PASSED](#usb) | A02 |
| 2 | FEX | [PASSED](#stage-2) | BLOCKED | [PASSED](#usb) | A03 |
| 3 | Vulkan | [PASSED](#stage-3) | BLOCKED | [PASSED](#usb) | A04 |
| 4 | Launch and input | [PASSED](#stage-4--intake-resumed) | BLOCKED | [PASSED](#usb) | A05 |
| 5 | DirectX | [PASSED](#stage-5--directx) | BLOCKED | [PASSED](#stage-5--directx) | A06 |
| 6 | Glide | [PASSED](#stage-6--glide) | BLOCKED | [PASSED](#stage-6--glide) | A06 |
| 7 | DOS | [PASSED](#stage-7--dos) | BLOCKED | [PASSED](#stage-7--dos) | A07 |
| 8 | StarLancer | [PASSED](#stage-8) | BLOCKED | [PASSED](#stage-8) phone and [Tab S9 Ultra](#galaxy-tab-s9-ultra) rounds, 300 s DEFERRED | A08, A31 |

Linux rows are BLOCKED by A32. See A22 for desktop reference gaps.

[Issue register](../issues/ISSUES.md) · [Current handoff](../handoffs/CURRENT.md)

For each run record date, commit, build host, APK digest if applicable, system image or device, ABI, page size, graphics backend, fixture version, launch mode, expected and actual output, status, logs and reproduction steps. Keep private captures local.

## 2026-12-27 · Stage 1

Started from e4030fd on the Android branch. Only the glossary and planning
tree were untracked. API 36 platform, Build Tools 36.0.0, NDK r28c and CMake
3.31.6 installed on Mac. Cold boot on port 5580 returned boot_completed=1,
API 36, arm64-v8a and PAGE_SIZE=4096. Mac build running separately.


Mac Stage 1 **PASSED** for the local gate. Clean assembleDebug executed 37
tasks. APK SHA256 `eceb48f3c6c6e72caab7974c433a6fa851313f96d2788310386f1ac54ca1a65a`. See
[build and lifecycle test](../../platform/android/README.md).
Stock image from Stage 0, host GPU, CPU two-color fixture, no machine data.
First manual cold/hot launches took 135/32 ms. Clean automated repeat took
141/22 ms in PID 2223. Log shows 4096-byte pages, resume, 1080x2400 post=0,
pause, window destroyed, resume, 1080x2400 post=0. Both captures at y=1200
matched RGB (16,80,128) and (48,192,96) at x=270 and x=810. Evidence under
build/android includes lifecycle.log, first.png, second.png, clean.log and mac.log.
Mac app build exited 0 with a 29 MB bundle and optional ISO setup toolkit warning.
Linux desktop build and Linux APK repeat remain TODO (A01, A02).

Stage 1 source commit `fb9dfc6`. Staged release check PASSED (7 files).

## Stage 2

2026-12-27 · Stage 1 environment, same AVD and graphics. **PASSED** on 4 KiB.
Rebuild with [these commands](../../platform/android/README.md). Local evidence
in build/android/fex.log, clean.log and lifecycle.log. APK SHA256
`e372a58eda0f743292d62b5e06c3ae5039468a28bc5c15b614f2dfe619c7eb23`.
The executable is an in-memory x86 fixture in the activity with explicit
FEX selection. PID 2399 logged guest blocks 01000010 and 0100000b, EAX 42
and four translations. After patch and invalidation the second path hit
01000010 and 0100000a, EAX 7 and three translations. Error 12 matched the
expected protected store. Readback stayed zero until restoring write access,
then returned 7. Launch 171 ms and resume 35 ms. The stricter address test
passed again in PID 2481 at 183/28 ms. No 16 KiB guest available.


Stage 2 commit `b10bc04`. Mac rebuild PASSED after the CPU changes (29 MB
application, build/android/mac2.log).

## Stage 3

2026-12-27 · Same Mac, emulator, API and ABI. **PASSED**.
Follow [build and smoke commands](../../platform/android/README.md).
Debug APK SHA256 `4b9b0c829a691573afbc87f3c1648384845faab6362a84add0079b104dbb4d22`.
App PID 2570 reported the Vulkan device on the host GPU, 16,384 pixels with
zero mismatches twice and successful native swapchain presentation each
time. The fixture uses fixed and runtime-compiled shader triangles. The
composited captures matched the reference samples. First launch took 556 ms
and resume 36 ms. Clean rebuild repeated in PID 2658 (241/34 ms). The FEX
suite ran on both cold launches. See build/android/stage3.log, lifecycle.log,
first.png and second.png. Linux X11, Linux scanout and physical runs TODO.


Stage 3 commit `862df20`. Stage 4 started after this commit. The first compile of desktop
runtime sources hit A15. See build/android/runtime-build.log.


## Stage 4

**BLOCKED at first attempt** · A05. Same emulator as Stage 3. Run dependencies.py,
clean assembleDebug, smoke.py and stage_machine.py as in the
[host commands](../../platform/android/README.md).

- PASSED · Android runtime build. SDK Ninja compiled the shared runtime,
  ARM64 fibers and the Linux launch provider. Clean Gradle assembled the
  debug APK in 13 s. Target and minimum API 36 reported by dumpsys package.
  SHA256 `4647eb449d3b6008f0b1458e63341583a50defd3d6a6d7cba32f1840919bb437`.
- PASSED · Emulator regression (PID 3242). A translated store reached
  both host and second guest view. A private remap read zero and preserved
  the other alias. Two offscreen fixtures returned 0/16384 mismatches
  each, both displayed captures matched after HOME, cold/hot 244/28 ms.
  Local build/android/guest-clean.log, lifecycle.log, first.png and second.png.
- PASSED · Invalid selector logged a diagnostic. Both desktop and direct
  selectors rejected an absent private machine (PIDs 3362 and 3410).
  No drive was created. Temporary marker transfer verified the lock,
  private ADB tar extraction, byte comparison and journal digest. Removed
  the markers. No Windows data was used for this test.
- PASSED · Mac app rebuild after adapter changes. Guest memory alias regression
  under FEX 7 checks and Unicorn 14 on 16 KiB (mac4.log and mac-alias.log).
- BLOCKED · Real installation staging. Nonblocking flock refused the read
  snapshot repeatedly. Desktop application holds the drive lock. See
  [A05](../issues/ISSUES.md). No launch, input or persistence result.
  Later stages depend on this installation.

Stage 4 adapter source `62fdc1d`. Staged release checks PASSED on 22 files.
Mac app also rebuilt after isolating the API table (mac-last.log).
Android FEX now aliases the runtime's registered file views at their
original offsets. The Linux native backend selection is unchanged.
Store guest evidence outside Git before moving to the graphics workloads.

## Stage 4 · Intake resumed

The desktop lock became available. Snapshot PASSED, the original was only
opened for reading. adb tar verified 4,224 files against the source SHA256
set including the journal. Mac emulator cold boot API 36 ARM64 pages=4096,
host GPU, debug APK from Stage 4. Direct guest PID 2169 launched Notepad
on FEX. Tapped File, Save As, typed port42, clicked Save and dragged the
title bar. HOME and resume kept PID, image and text. Device bytes matched
the keyboard marker and CRLF. Word Wrap changed off to on and guest exit
reported status=2 calls=16471 windows=0. New process PID 2454 opened the
desktop through FEX. Double-tap My Documents then port42 opened Notepad
through the text association, with matching text and Word Wrap still checked.
See private stage4-*.png under build/android. Desktop shutdown FAILED A17.


**PASSED** · Stage 4 on the Mac emulator. Same private machine, desktop
cold restart after the session hook fix. User shutdown logged flags=1
code=0, 125035 API calls and no guest error. The registry digest on the Mac
still matched its baseline. The emulator's journal changed twice. The host
had no port42.txt. See stage4-notepad-from-desktop.png, stage4-persistence.png,
stage4-shell-restart.png and shutdown.log in build/android, plus A17.
Stage 5 was IN PROGRESS at this checkpoint. Build each fixture outside the APK. Record the guest
binary SHA256 and distinct backend and display evidence for each run.


## USB

Physical ARM64 Galaxy S24 Ultra, Android 16 SDK 36, 4 KiB, Adreno 750,
1440 × 3120. PID 10789 cold/hot Activity 591/61 ms. APK SHA256
`e1d0fecbd66d7d0a761ec34e7434f458f74ebb5959ce408914c374216bb1416b`.
The SDK's adb selected the phone by transport, distinct from the emulator.
The process was unlocked already. The new APK installed into a fresh private
sandbox. Guest probes: four and three compiled translations, EAX 42 then 7,
protected store 12, section aliases PASSED. Vulkan mismatch count zero of
16384 before and after Home and resume, same PID. Both screenshots PASSED.
See private build/android/physical/lifecycle.log, first.png, second.png.

Stage 4 PASSED. Pinned phone import validated matching path/size digest and
journal. Notepad in direct mode (FEX) kept its screen across a USB disconnect
and reconnect. Typed device36, Enter, control, saved usb36.txt in guest
My Documents and toggled Word Wrap. PID 11235 ended without an error and
the device file matched exactly with CRLF. New desktop PID 14205 used FEX,
touch opened My Documents and usb36.txt in Notepad. Same two lines and checked
Word Wrap. Normal guest shutdown flags=1 code=0 calls=193150. Local physical/
guest-typed.png, shell-restart.png, shell-notepad.png and persist.png. No
physical 16 KiB check. Linux-built APK repeat remains outstanding.


Stage 4 commit bb425a5. Stage 5 was IN PROGRESS at this checkpoint. The original guest demo
showed a moving lit scene before instrumentation on the emulator. The guest
overlay hardcodes Metal in its source. Use GPU backend counters to identify
actual rendering. A18 tracks the failed flip timing and A19 the external
tutorial startup. Toolchain and downloads remain in ignored build/android.


Stage 5 first pass. FAILED 120 Hz vertical blank and no-sync rate (A18,
A21). Suspected host pacing. The emulator's still frame comparisons showed
65,168 pixels changed for plain, three for HAL, none for W, identical state
replay, gamma average 67.93 to 101.05. Windowed desktop matched teal but
119/210 indicated a mismatch or a misplaced fixture, investigate. Microsoft
Vertices using the ANSI window API drew in Vulkan with FEX. Mac desktop
baseline blocked on A22. Measurements are provisional until final comparison.


## Stage 5 · DirectX

Mac AVD and USB, same fixtures on the two private copies, capture only the
4:3 guest area on the phone. DirectDraw PASSED (A18). PIDs 5198/5302 and
18018/18149. For 120 frames, AVD flips 2000/991 ms, blank pairs 1999/1008.
Phone flips 1999/1007, blanks 2000/992. Both returned the requested refresh,
caps2=000a1000. Optimized demo no-vsync timing PASSED on both (A21).

DEMO3D scene suite PASSED. PIDs and command lines in directx-present.log and
physical/usb-scenes.log. On the AVD and phone respectively, changed plain
pixels 65168/65619, HAL channel deltas over eight 18/35, W-buffer changed
pixels 0/0, state block channel deltas 0/0, gamma mean 67.93 to 101.05 and
68.05 to 101.18. Windowed guest desktop is 1024×768. Mapping the samples
in desktop coordinates yielded 210/210 on both with teal outside. Guest
TnL HAL logged cube, bump, palette and DXT1. Hardware Adreno 750, emulator
host Vulkan. See A19, A22, A23 for the remaining external reference work.
Stage 6 independent emulator probe PID 6520 rendered Glide 2.61.00.0658.
Front buffer readback f800/07e0/0008. Recheck grid and external clear.

A23 PASSED. The fixed build (SHA256
2fb769ad7fe1039e6303bae883807327380c1e0f94a40c82d7876b8667a13156) passed
smoke through resume in PID 6949. In graphics-verified.log, AVD guest
7043/7148 returned 1999/992 ms and 2000/1008 ms. External triangle PID 7364
and phone PIDs 20630/20783 completed. Blue clear plus colored triangle on
both, physical/usb-retest2.log and physical/usb-triangle-grid.log. A25 still
needs an independent keyboard check. The CPU patch rebuilt from the pins.

Stage 6 was IN PROGRESS at this checkpoint. GRID PIDs 7462 and 20909. Version query and same
path provider 1, two TMUs, frame count 2 and f800/07e0/0008. 880/1331 Vulkan
draws before Escape and status 2. External test failed at A27. The selector
for the emulator remains CLEAR3. See clear-3-observe.log. CPUID commit 7349777.

Stage 5 Android workload results PASSED on both. Desktop graphics comparison
is still BLOCKED on A22. Stages 5 and 6 host comparison requires a GPU-visible
desktop session. Independent on-device gates continue from the same fixtures.
## Stage 6 · Glide

Android workloads PASSED. The private GRID.EXE native module handle 1912930304 (decimal)
and samepath=1, boards=1, tmus=2, stride=800h, f800/07e0/0008 matched on both
targets. C desk scaled to 640×480. Checked three points per cell at x=50,80,
110 and y=80 in all 12 cells. The two devices agreed at all 36 locations
including texture split, Z/W occlusion, fog, chroma and test alpha, LFB,
mipmap, cyan and alpha blend. The new RESTORE.EXE fixture saves two 312
byte blocks, copies the inner and reuses the original storage. PID 8439
restored the first exactly and recreated the reference image with zero
differing pixels. See grid-restored.log and grid-restored.png.

External test00 (Debian 2002.04.10ds1, sst1/glide/tests, source SHA256
a03f1f9f5d79972e8a17ad7d8855ad11d4e34a9498a9297b824bd436bc70eeda).
Built unchanged test00.c and tlib.c including tldata.inc and the original
headers via LLVM MinGW i686 Clang 23.1.8 -O1 -D__MSC__ -D__WIN32__
-D_USE_32BIT_TIME_T. Use the existing system CRT, short startup shim and
stdcall ordinals from src/win98_glide_exports.h. The private compat.h
redirects fflush(stdout) to fflush(NULL) for Win98. tlib and startup files
are in ignored clear-test/. The binary CLEAR3.EXE hashes to
dce62b1bcc1d2533f9ae738ae844db13256ccbe6edc8e1796e76e08d33b434c4.
Window → Space → blue with white console → Q. 479422/479459 of 480000
guest pixels exactly blue. AVD PID 8323 completed 884 swaps/readbacks and
13260 draws. Phone 21796 completed 161 and 2415. Samples reached 60 displayed
per second. Both status 2 with zero windows and empty error. See clear-3-observe.log,
clear-stop.log and physical/usb-clear.log. Desktop reference A22 still blocked.
Stage 7 was IN PROGRESS at this checkpoint. Build the interpreter first under build/android/dosbox.

## Stage 7 · DOS

Commit `2f632ad` includes the shared core packaging and mixer adapter.

PASSED on the emulator and phone from the same signed APK SHA256
205fc45079555ca2e9ecac4a615d74d22deba07744a2fdcd878ad730aba1252e.
NASM 3.02, tools/dos_probe_fixture.asm and tools/pause_dos_sound_fixture.asm
as private DOS COMs. API 36 arm64-v8a 4 KiB, interpreter only. Emulator first
launch PID 8556, later process 8877 and USB 23207 produced T → 13 → 12 in
C:\PROBE.OUT, advancing with A/B/C. White screen samples 119941/159097/
190723 and 119466/158622/190247. Exit code 0, crashed=0, guest window Closed
with a tap, status=2. Subsequent cold speaker program ran correctly. The
AVD tone PID 8806 rendered 271360 callbacks' frames with 263485 nonzero.
USB PID 23439 rendered 271360 with 262808 nonzero. See dos-repeat.log,
tone-one.log, physical/usb-probe.log, physical/usb-speaker.log and per-PID
logs. Single-slot coverage. Linux build and simultaneous DOS boxes pending.

Stage 8 FAILED first launch in 9012, A29. Translating Win32 through FEX,
16-bit helper missing. Game selectors begin on the emulator.


## Stage 8

Local source commit `c823c58`. Staged and full-index release checks PASSED on 5 and 4127 files. Whitespace check PASSED.

2026-12-27 · Same Mac, private installation and API 36 ARM64 devices as
above. 4096-byte pages. Debug APK SHA256 `b6e6d8c07f63fdd3348d91a6d830588b686aea3d2ba3dc6ad0b1b6cfdc23a4ac`.
Build, install with -r and run [the profiling recipe](../../platform/android/README.md#flight-measurements).
Keep captures local under build/android. AVD final probes in lifecycle.log PID 18180 PASSED
including protected store, brand, alias and Vulkan 0/16384 mismatches twice
across Home and resume. The first launch failure A29 was fixed. Both
guest logs identify FEX and Vulkan. These flights use shared Vulkan draws
and readback through USER to the Android window. The Stage 3 swapchain
test exercises the independent native presenter.

| Measurement | Apple Silicon AVD | USB phone |
| --- | --- | --- |
| Direct process | 9550 | 25600 |
| Intro from menu selection to first observed control, approximate | 75 s | 59 s |
| Controlled flight evidence | 21:05:45 to 21:11:08 | 21:10:22 to about 21:12:32, control first observed about 21:10:21 |
| Marked measurement | 300 s PASSED | 130 s PASSED, 300 s DEFERRED |
| Sample coverage | 295 intervals, 299334 ms | 130 intervals, 130099 ms |
| Window posts/s, mean | 25.79 | 59.57 |
| FEX translations | 14548 → 15789 | 14517 → 15916 |
| Vulkan draws | 1731098 → 6562947 | 1924976 → 7277756 |
| Zero-post windows | 0 | 0 |
| Round result | Left mission manually after 5 min | Timeout to menu, A31 |
| Exit, new title process, second exit | PASSED, 17861 | PASSED, 31335 |

Private evidence under build/android. Select Instant Action with touch,
wait for controllable flight, steer with direction keys, fire with Space
and use target and throttle keys. Held combinations came from Android
key injection over ADB. AVD flight-1.log and flight-remainder.log cover
the two consecutive control batches. See flight-9550-check-064.png through
-388.png. Steering and weapons responded, HUD, stars, ships and targeting
continued updating with no observed corrupt scene, sustained input loss,
pause, death or crash. Wall time and simulation time can differ. The AVD
was visibly slower. Escape, leave mission, confirm, Quit and confirm.
See flight-return-from-flight.log, 9550.log, flight-relaunch-check.png
and 17861.log. Both stop lines have status 2 and empty errors.

USB physical/combat-usb.log and flight-25600-check-026.png through -156.png
show the same controls. The owner observed correct rendering. Use the
130 s window rounded from the first observed control frame through the
last cockpit check. By -164.png the round had returned to the menu.
The activity remained responsive until Quit and confirmation at 21:14:05.
The foreground guard rejected further input after exit (A34). Cold Activity
launch logged 176 ms in physical/phone-restart.log. Title and normal exit
again at 21:14:50. Both direct guest exits reported status 2, empty errors.
No media prompt on either staged installation.

Independent SurfaceFlinger samples cover different intervals. AVD 7178
intervals over 276.07 s, p50/p95/p99 33.666/50.975/52.783 ms. One interval
115.598 ms exceeded 100 ms. Sampling gaps can contribute. USB 12262 over
205.47 s including menu, p50/p95/p99 16.643/16.644/16.846 ms, max 33.485 ms.
Recompute from the checkout root with these local files.

```sh
python3 -B platform/android/frame_summary.py build/android/9550.log 21:05:45 --presents build/android/timing-9550.ns
python3 -B platform/android/frame_summary.py build/android/physical/25600.log 21:10:22 --seconds 130 --presents build/android/physical/timing-25600.ns
```

AVD desktop shortcut PASSED. PID 18273 launched the desktop, opened the
game with touch, drew the title through Vulkan (26676 draws by shutdown),
returned to the desktop and shut down with flags=1 code=0 and an empty
error. See 18273.log, flight-desktop-game-closed.png and A33. No CPU,
graphics or control failure observed during either measured round.

Host report validation PASSED. The summary tool rejected a 300 s request on the shorter phone log. Repeated raw latency headers, pending and duplicate stamps yielded one interval of 16.667 ms for two distinct valid presents.

**BLOCKED** · Linux replay A32 and desktop graphics reference A22. **DEFERRED**
· optional 16 KiB validation, USB Alt+F4 A25 and 300 s on hardware A31.
See [issues](../issues/ISSUES.md). No five-minute hardware claim.


## Documentation release check

PASSED · A35. The staged checker accepted the three tool files, eight
Android Markdown files and the Stage 0 emulator screenshot. Reproduce with
`python3 tools/test_release_check.py`, `python3 tools/test_release_export.py`
and `python3 tools/check_release.py --staged --all`. Only the reviewed
emulator screen is permitted as an image in this documentation tree.
Full index PASSED on 4136 files. Separate source export FAILED on 225
existing missing document links reproduced with the prior tools (A36).

## Galaxy Tab S9 Ultra

2026-12-28 · Stage 8 physical replay on Samsung SM-X910. Android 16,
API 36, arm64-v8a, 4 KiB pages, landscape 2960 × 1848, Adreno 740.
Same debug APK SHA256 `b6e6d8c07f63fdd3348d91a6d830588b686aea3d2ba3dc6ad0b1b6cfdc23a4ac` as Stage 8.
A fresh private import of the closed host drive verified the matching
journal. Test files stay under build/android/tab-s9. The name of the
instant combat option on the English title screen is Instant Action.

**PASSED** · Hardware rendering and timed round. PID 23138 selected FEX and
Vulkan on Adreno 740. Direct launch with --measure, 60 Hz. Dismiss pilot
selection with a held Escape before touching the title action. Touch
selected the mission at 12:47:32. The launch sequence still had an external
view at +56 s. First confirmed controllable cockpit with active timer at
+62 s. ADB sent held Space and directional key combinations for steering
and fire, with additional targeting and weapon commands. See combat-23138/input.log.
Key injection stopped before timeout. The HUD, targeting, weapons and
scene moved through the captured sequence 062.png to 191.png. Countdown
went from about 01:46 to 00:01 across these captures. Damage tint was
visible. No crash, visible persistent rendering defect or lost control
observed. The game returned to its menu after the countdown. Quit and
confirmation produced status 2 with an empty error in 23138.log. Cold
restart in PID 30207 reached the title with the same backend. See
afterRound-preview.png, s9firstQuit-preview.png, 30207-start.log,
30207.log and relaunch-s9-preview.png. Left the tablet available
for the owner. Continuous 300 s remains DEFERRED per A31.

**PASSED** · Measured 110 s inside active combat. 110 samples covered
110047 ms. Average 59.63 Android window posts/s, range 53.95–62.00,
zero empty windows. Guest frames advanced 13618 → 20155 and Vulkan
draws 2310677 → 6810046. Submissions 13837 → 20382, readbacks
13617 → 20154 and FEX translations 14519 → 16137. The interval included
115 firing and steering combinations. Capture and presentation rates
measure different parts of the pipeline.

The first latency collector searched for a VRI prefix absent on this
system. Used the app's NativeActivity layer containing its PID instead.
The first batch ended early, so analyze only the continuous overlap with
the second batch. Pair logcat wall and monotonic sample times by identical
counter records in monotonic.log. Select actual presentation stamps from
post2.txt for the combat interval and discard duplicates and pending rows.
The resulting combat.ns spans 67.42 s with 4026 intervals. Median 16.67 ms,
p95 and p99 25.00 ms, maximum 41.67 ms. No interval exceeded 100 ms in
that subset. Reproduce from the checkout root with private evidence.

```sh
python3 -B platform/android/frame_summary.py build/android/tab-s9/23138.log 12:48:35 --seconds 110 --presents build/android/tab-s9/combat-23138/combat.ns
```

## Galaxy Tab S9 Ultra · Flight resolutions

2026-12-28 · **PASSED** timed rounds on the same Adreno 740 tablet.
Source base `9e8d4e9`. The first run used the Stage 8 APK with the
original Windows resolution already verified at 1024×768×32. For the
second, installed a signed update in place. SHA256 `4e539bf52100a426233df5848551891b4dee05ada425e227a323b9a67f2810d2`.
Verified identical guest INI, launch selector and registry digest across
the update. The APK adds optional startup desktop sizing (A39) and logs
the Windows desktop and per-sample display mode. Both runs used direct
launch, FEX, Vulkan, 60 Hz and the same Instant Action input pattern.
The matching Windows size matters for modes outside the fixed driver list.

On the private C drive change Xres and Yres in starlancer.ini, [Device],
with Windowed=0. Keep Device=1. Use 1024×768 then 1280×1024. The launch
selector's optional fifth line sets the latter desktop for that session.
See [launch settings](../../platform/android/README.md#fullscreen-games).
Test the title and mission separately. The title uses 640×480 in both.
In the first mission, four in-flight pointer measurements reported mode
and canvas 1024×768. In the second, startup logged desktop=1280x1024x32.
All 99 combat samples showed mode=1280x1024x16. Four timed pointer probes
confirmed the 1280×1024 canvas. The tablet stayed at 2960×1848 landscape.

| Measurement | 1024×768 | 1280×1024 |
| --- | --- | --- |
| PID | 32492 | 8815 |
| Touch selection | 13:02:04.575 | 13:08:10.871 |
| Combat sample start | 13:03:13 | 13:09:19 |
| Active window | 100 s | 100 s |
| Window posts/s | 54.71 | 45.64 |
| Actual presentations/s | 54.71 | 45.61 |
| Median interval | 16.67 ms | 25.00 ms |
| p95 interval | 25.00 ms | 25.00 ms |
| p99 interval | 41.67 ms | 33.33 ms |
| Longest interval | 50.00 ms | 50.00 ms |
| Input combinations in sample | 107 | 109 |
| Guest exit status | 2 | 2 |

The 061.png high-resolution capture still shows the flyby. Use the same
100 s interval in the cockpit in both runs, starting about 68 s after
selection. Combat HUD visible by +62 s at 1024 and +66 s at 1280.
SurfaceFlinger recorded 5470 and 4560 intervals over 99.97 and 99.98 s
respectively. Actual presentations per second count Android layer timestamps,
including repeated content. Different combat encounters and build instrumentation
make this a single-run comparison. The 5:4 canvas has wider side bars.

Touch probes 30 s apart recorded the actual display mode. Auto input used
Space, steering, targeting and weapon key commands for the same elapsed
segment. Both runs showed moving ships, weapons, damage, HUD updates and
continuous rendering through timeout. No crash, lost controls, visible
persistent graphics corruption or display gap over 100 ms in the measured
windows. Both returned to the menu. The first capture loop stopped on a
foreground check after input finished. Verified its menu separately.
The second round lasted longer. See 229.png and 231.png. Both exited from
the confirmation dialog. PID 14571 cold-launched at the high desktop size,
reached the title and exited normally again. Restored the original tablet
INI and launch file byte for byte. Windows still has 1024×768 stored.
The original host installation was only used for the earlier import.

Private evidence in build/android/tab-s9 contains the three PID logs,
round1024end-preview.png, quit1024-preview.png, initial14571-preview.png
and combat-<pid> folders with timed shots, input.log and presents.txt.
Android debug build PASSED with Gradle 8.11.1. Eight mocked CLI cases
covered defaults, both requested sizes and invalid syntax and bounds.
SurfaceFlinger samples cover the test activity layer identified by PID.
Align monotonic and wall-clock measurements using identical app counters
and trim deduplicated actual present timestamps to the selected interval.
See A40 for the layer name. Recheck each window with the commands below.

```sh
python3 -B platform/android/frame_summary.py build/android/tab-s9/32492.log 13:03:13 --seconds 100 --presents build/android/tab-s9/combat-32492/combat.ns
python3 -B platform/android/frame_summary.py build/android/tab-s9/8815.log 13:09:19 --seconds 100 --presents build/android/tab-s9/combat-8815/combat.ns
```

## Android on-screen frame rates

2026-12-28 · **PASSED** opt-in overlay on the Galaxy Tab S9 Ultra, Adreno
740. Android debug build installed in place after checking the guest was
idle. INI, registry and launch selector digests matched across installation.
Used direct launch with --fps and --measure at the original 640×480 setting.
No changes to the runtime translation, graphics submission or readback paths.

PID 17274 logged Vulkan and FEX, reached the title and flew a timed round.
At 13:24:47.722 the sample reported 52 completed window posts over 1003 ms
and the primary DirectDraw count rose from 5594 to 5650. The activity
showed FPS 52 DX 56. Both values also reached 60 during flight. The overlay
returned after Home and hot resume in the same process. Vulkan draws reached
2803674 at the marked sample. Normal menu exit status 2 at 13:27:06.508.
Private evidence in build/android/tab-s9 includes 17274.log, fps-now.png,
fps-resume.png and the prior pre-overlay captures. The owner's separate
observation at 640×480 was about 40–45 FPS with another ship on screen.
Record that as observed performance, outside the resolution comparison.

The host sanitizer check covered padded stride, clipping, tiny and large
surfaces, rounding and zero duration. Mocked launcher checks covered all
eight combinations of measurement, overlay and desktop sizing, and probe
rejection. **DEFERRED** · off/on retest on the same APK. The owner ended
testing after confirming the readout was useful. See the [usage notes](../../platform/android/README.md#on-screen-fps-counter).

## Relative input and foreground display

2026-12-28 · **PASSED** A41 and A42. Android 16 arm64-v8a debug build on
the Tab S9 Ultra, Samsung Book Cover Keyboard trackpad, Adreno 740
Vulkan and FEX. APK SHA256
`0f7cc97dcec4161fecb8b5f58fa15182475d75315c252cd078a27dba13f0c046`.
Private Windows and game copy on the tablet. In-place APK update verified
journal, selector and INI digests. Source installation untouched.

**PASSED** · Resume and idle. Guest PID 28854 cold-launched to the title,
640×480 on a 1024×768 canvas. The tablet reported stay-on disabled and
screen timeout 120000 ms. Last input at uptime 3973444 ms. At uptime
4098.50 s the activity was still foreground and the screen awake. Window
Manager attributed its display hold to Neo98 for 133.246 s. No pointer
events occurred. The game was still posting 60/s. Home removed the hold.
Resume reported HOT, same PID, and the window reacquired its request.
See awake-idle-28854.png and awake-return-28854.png under build/android/tab-s9.
This checks Android power handling. The Windows guest retains its policy.

**PASSED** · In-flight pointer and title. PID 32010, same device and APK.
See --measure relative source and button rows in the PID log. The older
host treated an event 45 px from the warped USER cursor as 45 px of new
travel. A controlled 10-pixel mouse movement and reverse now sum to
+10 and −10. In flight, replayed from the same start with both Android
mouse and finger swipe sources over 435 ms. Each produced +36,+6 then
−36,−6, including a stationary anchor. Camera and HUD changed in the
cockpit. Tested separate button presses far apart with the same game
pointer. Each reported 0,0 and delivered one press and release. A
−9,+245 swipe reached Instant Action without clicking. A single tap
at 115,81 started the mission at the software cursor. After timeout a
+22,+248 swipe reached Quit. See touch-instant.png, play-at-cursor.png,
actual-mouse1.png, actual-touchscreen-1.png and motion-quit-test.png.

While the tablet was available to the owner, the session also recorded
normal Android motion events from both sources. From 14:02:12 onwards
145 nonzero mouse updates and 2336 screen steps followed the preceding
scaled sample with zero mismatches. Maximum absolute component 12 and 11
respectively. These are measurements of the packets sent to DirectInput.
Games can still apply their own sensitivity. No gain adjustment in Neo98.

**PASSED** · Windows desktop and native regression. A dedicated headless
API 36 ARM64 AVD on port 5580 received the identical signed APK. PID 2167
logged exclusive=0. A touch opened Start at 40,754. Mouse clicks at
749,482, 35,753 and 88,715 dismissed and reopened Start and selected
shutdown. Touch on OK at 450,398 ended the session flags=1 code=0 and
guest status=0. Each was within one guest pixel of the requested location.
Restored the original private launch file. Shut down the headless AVD.
Local logs and captures in build/android/pointer-avd. The host regression
tools/test_android_pointer_motion.cpp passed with AddressSanitizer and
UndefinedBehaviorSanitizer. It covers device, gesture and resolution
switches, subpixel steps across letterboxing, cancellation and hover.

## Exclusive game pointer capture

2026-12-28 · **PASSED** A43 capture and routing, SM-X910. APK SHA-256
`4d63ff947864fbb1448493cc3134cae80189493256608b0cd28cb9af91f278ce`. Local
evidence in build/android/tab-s9. The offline Gradle build and the host
tools/test_android_pointer_motion.cpp regression passed with address and
undefined behavior sanitizers. Tests include repeated travel beyond the
screen edge, fractional movement and a new contact at another position.

* Initial PID 6304 acquired capture. Home released it. Resume acquired it
  again. The game's own arrow moved to Quit and Yes (cap-quit.png and
  cap-target.png). Exit returned the cover to UNCAPTURED. Injected pad
  swipes in this build sent changing X/Y and zero RELATIVE_X/Y in Android
  ABSOLUTE capture mode. Switched to contact differences for that source.
* Final build PID 9460 started the Windows desktop with no capture owner.
  Mouse at 1450,735 posted 499,305 with exclusive=0 and both button edges.
  The desktop rendered Explorer. Alt+F4 ended the session with status=1.
  Restored the tablet launch selector byte for byte before running the game.
* StarLancer PID 10207. Verify with adb shell dumpsys input, checking Current
  Window with Pointer Capture and the cover's capture mode. NativeActivity
  owned the pointer in ABSOLUTE mode, cursor alpha 0. Home showed None and
  UNCAPTURED. Resume in the same process restored capture. Two injected
  input touchpad swipes (330,402 to 480,439 and 930,866 to 780,829) gave
  66 nonzero updates with no button edges. Coordinates started at 320,240,
  reached 358,249 and finished at 321,241. See 10207.log and
  capture-menu-final.png. Game menu visible on return.

**IN PROGRESS** · Physical cover feel, tapping and held fire after capture.
The tablet reports the attached cover's capture state. The motion replay
used Android shell touchpad events. Await hands-on results.

## Captured touchpad orientation

2026-12-28 · **FAILED** A44. Owner reproduced swapped axes with the
physical cover after A43. The injected swipes verified confinement and
distance only. Tablet dumpsys input reports 1071 by 1763 for the cover,
both axes 15 units/mm. The display is 2960 by 1848 with rotation 1.
**PASSED** · The signed host regression covers all four directions after
rotation. PID 11843 on the S9 recorded touchpad device 14 range 1071x1763.
The owner then reported upward movement on an upward swipe. Two real
upward strokes grouped with 170 ms idle separation gave +23,-268 and
+33,-238. API 36 ARM64 emulator PID 2172 acquired capture for the same
axis build. A virtual touchpad swipe +54,+27 produced +31,+15 guest pixels
at 640x480 on a 1080-wide picture. Its virtual device ID -1 has no pad
ranges. Touchscreen gestures navigated to Quit and Yes. Exit status 2
released capture. Restored the emulator selector and closed the AVD.

## Captured touchpad gain

2026-12-28 · **PASSED** A45. Doubled pad travel in exclusive games.
The sanitized host test passed. 900 one-unit steps towards the top gave
488 guest pixels on a 640x480 canvas stretched to 2360x1770. Each step
produced zero or one pixel. In-place installation and cold start on S9 PID
12628 passed. Android reported the activity as capture owner, ABSOLUTE
mode and pointer alpha 0. Selector verified. APK SHA-256
`c87c88f15300da56897b249f98371fbc70f36d99f9dd340c841b8963c0fb814e`.
Physical cover PID 12628 reported the same 1071x1763 ranges. At 640x480,
27 groups of motion separated by at least 170 ms included +701,+479 over
82 packets and -455,-429 over 72. The relative path continued at the edge.
Button down and up arrived at 508,236 with the same position, 101 ms apart.
Flight switched to 1024x768x16 and displayed 55/s at 14:40:40. The owner
had control throughout. Check subjective aiming and sustained fire with
the owner. No additional automated tablet input after the restart.
## Tablet desktop startup

2026-12-28 · **PASSED** Owner confirmed natural cover movement in the
A45 build. The direct game session PID 12628 ended at 14:42:36 with
status 2 and empty error. Replaced only the user 0 private launch selector
with desktop, blank arguments, 60, measure, blank display override and fps.
Cold launch PID 13642 logged desktop mode and FEX. Explorer displayed
StarLancer at 1024x768x32 and Android reported no capture owner. See
desktop-default.png and 13642.log in build/android/tab-s9.
**PASSED** · Same-session exit on the API 36 ARM64 AVD. The AVD still
reported a direct selector after cold boot. Restored its saved desktop
file again with sync before testing. PID 2160 opened the desktop. Two
taps on the shortcut launched the title. Android reported the activity
as pointer capture owner. Quit and Yes returned to the desktop under PID
2160. Capture released. Start opened on the same desktop. Local evidence
in build/android/pointer-avd includes 2160.log, desktop-cycle-start.png,
desktop-cycle-launched.png, cycle-confirm-7.png and cycle-back-desktop.png.
The S9 owner was using Control Panel during this separate regression.

## Desktop text scaling

2026-12-28 · **PASSED** A46. Saved text-before.png on the S9 at the
owner's request. The 2960x1848 capture contains a 2464x1848 picture. The
presenter truncates source coordinates on both axes at 2.40625x.
**PASSED** · Native window regression on API 36 ARM64. Offline debug
build SHA-256 `bce8a12bad86aabb6a1a3d579efc469816148ee2039f2fca5fd38c6b482b2adb`.
Run clang++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined
on tools/test_android_desktop_scale.cpp. The binary passed edge and color
tests, stride padding, diagonal mixes, integer zoom, game and reduction
checks. Each of the 32 one-pixel lines contributed 77/32 of its source
weight within one intensity unit.

On emulator-5580 set the test window to landscape 2464x2160 to leave system
bars outside a 2464x1848 guest picture. PID 2954 rendered the desktop with
FEX. Open Start, Settings, Control Panel, Gaming Options, Add. Scroll to the
bottom, select the first SideWinder, capture, cancel both dialogs and shut
down. PID 2954 logged session flags=1 code=0 and status=0. Restored size
and free rotation. Checked original desktop selector, synced and closed
the AVD. See build/android/pointer-avd/scale-list5.png and 2954.log.
The tablet update preserved the selector and registry journal digests.
PID 17605 entered desktop mode. Reopened the same dialog on the S9 and
selected the same row. The white list rectangle [1045,711,1580,864) had
two gray values before and 243 after with 11968 intermediate pixels. The
stems now have consistent weight at native size. The owner requested a
restart. Cancelled Add, closed Gaming Options and restarted the activity
with Alt+F4. PID 18501 logged desktop mode and reached Explorer. Tablet
evidence in build/android/tab-s9 includes text-before.png, text-after.png,
desktop-comparison.png (S9 before above S9 after), scale-restarted.png
and 17605.log. The earlier Alt+F4 activity exit logged status 1. Both
Windows shutdown and logoff on the emulator reported status 0.

## Immersive guest window

2026-12-28 · **PASSED** A47. S9 PID 18501 at 1024x768. The 2960x1848
capture bars-original.png shows Android status icons covering the title
and its taskbar covering Windows Start. Android reported both insets visible.

Updated the offline APK in place after closing the tablet session. The
private launch selector and journal matched before and after install.
APK SHA-256 `9f2e30c1fcace7c173202c357363b85e2d0870c48137d1267258559f181645e7`.

* S9 PID 20905 cold-started the desktop. dumpsys window showed statusBars
  and navigationBars visible=false. At x=322 injected touchscreen taps at
  y=0 and 1847 generated both down and up at Windows 30,0 and 30,767.
  Tapping 322,1817 opened Start. Opened My Computer maximized, then tapped
  2687,19 to close it at 1013,7. Home exposed both system bars. Returning
  to the same PID hid them again. Desktop motion continued after return.
  Evidence under build/android/tab-s9 includes 20905.log, immersive-open.png,
  imm-edge-start.png, imm-edge-computer.png, imm-edge-close.png and
  imm-s9-ready.png.
* API 36 ARM64 AVD PID 2176. Acknowledged Android's first fullscreen
  hint. Start opened at 323,1817 and Restore worked at 2665,19. Swiping
  down from y=0 revealed both system bars temporarily. Home and resume
  returned to immersive mode. After resume the AVD with a forced display
  size and rotation accepted desktop clicks but repeated Start taps near
  the edge failed to reopen the menu. See A48. Restored physical size
  1080x2400 and free rotation. Start and shutdown worked. The guest
  exited status 0 and the emulator was closed. Local evidence under
  build/android/pointer-avd includes imm-start2.png, imm-top.png,
  imm-reveal.png and 2176.log.
A48 · **IN PROGRESS** Follow-up with a temporary measured desktop on the
AVD. PID 2135 logged both edges at 30,755 before and after Home. Start opened
both times (imm-return-log.png). After an edge swipe and another Home cycle,
the same button and coordinates reached USER but the menu stayed closed.
The swipe also generated a left drag from 751,0 to 751,120. Opening and
closing My Computer restored Start (imm-after-close.png). Windows shutdown
returned status 0. Restored the saved selector, size and free rotation and
closed the emulator.

## Guest Alt+F4

2026-12-28 · **DEFERRED** A25 by owner request. API 36 AVD desktop PID 2135. Open My
Computer, run adb shell input keycombination -t 200 KEYCODE_ALT_LEFT
KEYCODE_F4. Explorer desktop remained in front. Reopened My Computer and
repeated with KEYCODE_ALT_RIGHT. Desktop survived and Start opened in PID
2135. See altf4-baseline.png, alt-zero.png, alt2-window.png, altf4-right.png
and imm-after-close.png in build/android/pointer-avd. The Samsung tablet
registered a reserved close gesture and removed both host tasks during
the reported shortcut tests. See [A25](../issues/ISSUES.md#a25--host-takes-altf4-before-guest-dispatch--high--deferred).

## Mac ZIP import and shared storage

2026-12-28 · **PASSED** A49. The owner wants an internal ZIP browser,
permission request and an installation accessible from Android file managers.
Use Documents/Neo98 on primary shared storage. See the current machine
under build/android/mac-machine for the closed source snapshot. Work on
the dedicated emulator before updating the owner's installation.

A49 · **PASSED** Settings navigation and extraction. AVD owner 0 denied
and retried the app-specific storage setting, enabled it, selected the
built-in browser and rejected the broken journal. No public target or
staging residue from that run. Finder-style wrapper containing 4456 ZIP
entries including metadata extracted 4232 regular files below C and the
matching journal. Native startup **FAILED** A50 on PID 2190. Retain the
published machine for the corrected adapter.

A50 · **PASSED** The updated native session uses the common lock protocol
under files/documents-C. API 36 ARM64 AVD PID 2730 verified the lock owner,
started Windows via FEX, ran Notepad, and saved a 19-byte marker under
C/My Documents. Read the file through Android shared storage. Start, Shut
Down exited with flags 1 and status 0. C.registry changed from 1518497 to
1537677 bytes. Cold PID 3171 returned straight to Explorer with the marker
present. Guest shutdown again reported 0. See first-external-start.png,
shared-saved.png, external-start2.png, 2730.log and 3171.log under
build/android/mac-import.

The owner clarified that the old private debug machine was a temporary test
fixture and requested a clean ZIP installation on the S9. Removed private
drive detection and copying from the user flow. The owner requested a
clean reinstall, so the prior test run is excluded from ZIP acceptance.
The old debug adapter remains for dedicated native probes.

A49 · **PASSED** Clean S9 install from the owner's Mac ZIP. Shut down the
prior Windows session through Start and verified status 0. Read back both
prior Android test copies before the owner-requested reset. Closed source
`$HOME/Neo98` locked during archive creation. The read-only snapshot included
C, all hidden indexes and C.registry under a single parent. Source file
sizes, modification times and journal digest were stable. The ZIP contained
4529 entries, 1435178268 bytes. Verified the transferred ZIP with SHA-256.
The S9 owner granted All files access in Settings after the clean install.
The current APK SHA-256 is `3d8cdc06828b084c690b9acbce483ed63cb28939989445af8bfd19037c3c9e3d`.

* API 36 Tab S9 Ultra, owner 0. Uninstalled just this app for user 0 and
  removed its verified prior test drive. Checked no selector, no setup
  permission and no destination. Opened the internal browser and selected
  Download/Neo98.zip. Confirmed the review page. Checked the progress view,
  staging and publication. PID 12930 logged desktop FEX at 16:14:16. ADB
  verified the initial C.registry SHA-256 against the Mac source and the
  private selector contained desktop. No files/machine. 4298 archive files
  under C minus three metadata records gave exactly 4295 live files under C.
  Compared the path sets after case folding and Unicode normalization.
  Rechecked after cold boot. All 4295 paths remained and Windows added
  one more file. The launcher resolved to SetupActivity.
* Opened Samsung My Files and navigated Internal storage, Documents, Neo98.
  Verified C and C.registry in the listing. Entered C and found My Documents.
  Returning to Neo98 retained the same running guest. Windows Shut Down
  produced flags=1 code=0 and status=0. The public journal grew from
  2547986 to 2580107 bytes. Cold PID 15896 started Explorer without another
  extraction. No staging directory remained.
* Local evidence under build/android/tab-s9/mac-import includes s9-fresh.png,
  s9-zip-browser.png, s9-zip-confirm.png, s9-zip-progress.png,
  boot-clean-windows.png, s9-resume-shared.png, s9-cold-zip.png and 12930.log.
  Sensitive archives stay under ignored build/android. Never stage them.
* Host test tools/MacMachineTest.java **PASSED** on JDK 17. Covers a flat
  root and wrappers, hidden indexes, missing files, duplicate names, path
  traversal, unsupported names, simulated interruption and existing data.
* **PASSED** AVD debug update to the same signed APK. PID 3628 resolved
  the saved shared folder, opened Explorer, retained the Notepad marker
  and exited cleanly via the Windows shutdown dialog. Restored the AVD
  display defaults and stopped it. See zip-clean-emu.png and 3628.log.

## Android Machine overlay

2026-12-28 · **PASSED** The owner approved the four tabs and Machine
controls. Reserve D for a writable installation-local folder or selected
replacement. Reserve E for the CD-ROM. Validate upgrades before changing
the tablet and test clean installs on the dedicated API 36 AVD.

**PASSED** Internal D. MacMachineTest on JDK 17 verified D/Saves in an
enclosed Mac ZIP, an empty new D when absent and idempotent creation for an
old installation retaining a sentinel. Debug install -r on the idle Tab S9
preserved the registry SHA and launch file. Setup created Documents/Neo98/D
and Explorer PID 9847 showed C: and D: as fixed volumes. Evidence under
build/android/menu/d-first.png and d-guest.png.

**PASSED** Back, tabs, pause and report on AVD PID 2500. Back and the
keyboard shortcut opened it. Arrow keys switched tabs and selected Pause.
Back reopened the paused menu with Resume. Write crash report produced
report.json, report.md and screenshot.png in Documents/Neo98/Reports.
Restart entered the Windows desktop and the safe boot displayed its warning.
Returning to normal **FAILED** A51. Shut down Windows opened the guest
confirmation and Enter exited with status 0. See build/android/menu/2500.log,
overlay.png, tab.png, pause.png, paused-open.png, report.png and power.png.

**PASSED** API 36 replacement build retained the read-only PanelTest
folder on drive D. Debug PID 4815 → safe mode PID 4940 → normal PID 5080
returned to the regular guest. Explorer saw the fixture CHECK.TXT and
the E: ISO with the fixture WIN98 directory. Eject cleared the saved path.
An injected 3-finger chord (14 ms spacing, touchscreen events) opened the
menu without a button transition. Repeated it on the paused chip. PID
4424 showed the original Close Program dialog, cancelled it, closed an
application via guest Alt+F4 and opened the Windows shutdown dialog.
The latter ended with session flags=1, code=0 and status 2. Captures under
build/android/menu include ctrlDelete.png, altclosed.png, shut3.png,
eiso2.png, disc-empty.png, touch3.png and pause-gesture.png.
**PASSED** Final APK, API 36 arm64 AVD. Cold launch PID 6082 on the
existing public machine. Injected three simultaneous finger contacts via
Android InputManager opened Machine. Measurement showed paused=1 with no
guest button transitions. Ctrl+Alt+M stayed in Windows with the option off
and opened the panel again after re-enabling it. ISO persisted on E through
a cold restart. Eject cleared it. D accepted the writable folder. Moving
the test folder aside then restarting booted PID 6978 using Internal D with
the old path still visible. Return to Internal D cleared the preference.
Shutdown showed Windows confirmation and exited status 0. Restored desktop
selector and physical screen size. Cold PID 7346 booted, showed the dialog
again, then exited with flags 1 code 0 status 0. Stopped the AVD. Captures
in build/android/menu include avd-last.png, shortcut-off.png, restoreISO.png,
dmissing.png, power-last.png, properPower.png and basicEnd.png.

**PASSED** Host ASan/UBSan test_host_volume 260 checks including an open D
handle, E unaffected and D available again on close. JDK 17 MacMachineTest
passed with an isolated temporary fixture and explicit scratch directory.
The initial harness calls omitted the cdrom fixture and Java scratch
argument. Both tests passed with the required inputs.

**PASSED** Tab S9 Ultra PID 9847 guest shutdown status 0. In-place APK
update preserved the SHA-256 of C.registry and the desktop launch selector.
PID 16903 opened Explorer with FEX. Back, Ctrl+Alt+M and three injected
touchscreen contacts opened the menu. Touch Pause, chip resume and Esc
returned to Windows in PID 16903. See s9keys.png, s9pause.png, s9-three.png,
s9ready.png and the PID logs. Test helper removed. **TODO** physical
finger test, game capture release/reacquire with cover, physical SD/USB,
CD audio playback, live open-file refusal in Windows and busy DOS refusal.

A53 **FAILED** on the initial build. The previous APK missed an injected 184 ms placement
and an 800 ms hold. A fast 33 ms placement opened it. The first debug
fix opened at the third contact while the fingers were still down, with
two extra guest click pairs on slow rolls. See slow-old.png, fast-old.png,
stagger-new.png and 2447.log in build/android/menu.
**PASSED** A53. API 36 PID 3307, desktop measurement mode, Android
touchscreen events, 3 contacts, first finger up first. Recorded time to
finger three was 32–404 ms. Held for 23–2000 ms. 11 openings and zero
guest button transitions before the ordinary pointer test. Checked the
paused flag 400 ms into the 2 s hold and again after lift. A two-finger
hold left Windows running. A tap and a double tap sent exactly three
button pairs and opened My Computer. See 3307.log and double-normal.png.
Windows shut down with status 0. Restored desktop selector and stopped AVD.

**PASSED** Tab upgrade after PID 16903 shutdown status 0. install -r
preserved the registry SHA, launch selector and menu preferences. PID
24433 opened Machine with a 183 ms placement and two-second hold injected
as touchscreen fingers. See s9-held.png, s9-slow-touch.png, s9-after-chord.png
and 24433.log. Removed the test helper. **PASSED** Owner confirmed the physical gesture feels much better.
## Optical media · BIN/CUE

**PASSED** API 36 ARM64 AVD on the gesture-fix APK. Open Machine,
choose Mount image or folder and select Sample.cue in a shared test
directory. Its FILE entry names "Sample Data.bin" BINARY, with TRACK 01
MODE1/2352 and INDEX 01 00:00:00. Used a synthetic ISO 9660 directory,
23 raw data sectors, test data at offset 16 and padding in place of
physical-disc parity. No audio tracks. The fixture directory CUE98
distinguishes this test from the earlier plain ISO.

PID 2164 mounted the sheet at E. Explorer opened E:\CUE98 and Notepad
read "Machine overlay" from PROOF.TXT (15 bytes). Closed Notepad and
Explorer and confirmed Machine → Restart. PID 2659 automatically mounted
the same sheet. E:\ contained Cue98. Eject reported CD-ROM ejected, E
showed Empty and the saved disc path was empty. Guest shutdown flags=1
code=0, stop status 0. Removed the two fixture files, restored the desktop
selector and stopped the AVD. See build/android/menu/2164.log, 2659.log,
cue-folder.png, cue-mounted.png, cue-text.png, cue-restored.png and
cue-ejected.png. Mixed-mode audio playback is **TODO**.
## Secondary clicks

**FAILED** API 36 desktop measurement PID 2146. Android shell-injected
mouse secondary DOWN/PRESS/RELEASE/UP became a Windows left click at
769,444. Standalone button transitions and a two-finger tap produced
no guest click. See build/android/menu/2146.log and A54.

**PASSED** A54. Debug arm64 build, API 36 emulator PID 3072 on the
existing desktop, measurement enabled. A shell test helper sent Android
MotionEvents via InputManager to the focused activity. SOURCE_MOUSE with
DOWN, PRESS, RELEASE, UP at guest 769,444 and a cover-style MOUSE plus
TOUCHPAD DOWN, UP at the same spot each opened the desktop menu. The
first finger of a two-contact tap landed at 331,289. Lifted the first
finger first. Explorer displayed the context menu at that spot. Each
case recorded one button=2 and one button=0. Left click recorded 1,0.
Three contacts opened Machine and the trace contained eight transitions
total. Evidence in build/android/menu/3072.log, button-guest.png,
button-corner.png, button-pair.png and button-triple.png. **BLOCKED** A
standalone PRESS/RELEASE injection without a DOWN window failed in Android
InputDispatcher. The successful mouse case used the complete sequence.
Windows shutdown status 0. Restored desktop, removed helpers and stopped AVD.

**PASSED** S9 PID 24433 ended status 0. Replacement install preserved the
registry hash, controls and selector. PID 28565 displayed the Windows
desktop menu for both injected mouse and cover sequences. Captures had
identical pixels. Two touchscreen contacts at the shortcut opened the
shortcut menu. Esc dismissed each. See s9-secondary-{mouse,cover,chord}.png
and s9-secondary-ready.png. Removed helper files. **IN PROGRESS** physical
keyboard cover corner, touchpad two-finger gesture, Bluetooth secondary
and captured DirectInput testing.

**PASSED** clang++ C++20 with -Wall -Wextra -Werror, then
build/android/menu/android-pointer. Covers swapped contact indices, duplicate
lift, movement rejection, contact replacement, long hold and existing
relative motion checks.

## Video tab and live FPS controls

**PASSED** Built assembleDebug offline with JDK 17. Added a fifth tab,
Video, with a Show FPS counter checkbox. Saved choice overrides the initial
debug selector default. The native worker reuses the existing FPS and DX
sample. A first sample requests a post so a static desktop can show it.
Measurement logs remain independent. Tested with the existing AVD and S9
installations.

**PASSED** API 36 arm64 emulator, desktop with measure. Default off PID
2184, zero glyph pixels. Keyboard Left wrapped from Machine to Video. Tap
enabled FPS. Closing showed the readout in the same process, 612 glyph
pixels. Machine restart PID 2602 retained it, 720 pixels. Switched off with
the keyboard using Space. Zero overlay pixels on close, after another
sample, and after cold reboot PID 2873. Matched Android RGB (204,255,138)
against the visible picture crop. The initial checker expected the
opposite red and blue byte order. Verified the screenshot and reran the
check with the Android capture format. Shutdown flags=1 code=0 status=0.
Stopped AVD. See build/android/menu/fps-{default,enabled,reopened,removed,
still-off,cold-off}.png and 2184.log, 2602.log, 2873.log.

**PASSED** Tablet PID 28565 Windows shutdown with status 0. Debug replacement
kept the registry SHA, shared controls and desktop selector. Desktop PID
31001 opened Video. Tapped the checkbox and Close. The FPS and DX labels
were visible over the idle Windows desktop after the first sample, 3332
glyph pixels. Tapped Video, unchecked the option and closed. Zero pixels,
preference false, same PID. See s9-fps-tab.png, s9-video-checked.png,
s9-fps-live.png and s9-video-off.png. Left Windows running on the tablet.
## Android Network menu

**PASSED** API 36 ARM64 AVD, NDK debug build, existing Mac guest in public
storage. The Network tab showed adapter 10.0.2.16. Internet started checked.
Incoming LAN sockets and Wi-Fi in Windows started unchecked. Tested persisted
settings using the same profile at each cold launch.

* **PASSED** Built tools/network_listen_fixture.c using the existing
  tools/test_network_listen.py toolchain. With LAN enabled PID 3261 bound
  0.0.0.0:24612. Android toybox nc exchanged TCP ping and UDP pong against
  10.0.2.16. With LAN disabled PID 3700 bound 127.0.0.1:24618. A TCP probe
  on the LAN address was refused. Loopback echoed both probes. Both logged
  LISTEN PASS and exited status 2 (direct ExitProcess without error).
* **PASSED** Built a Win32 client using the fixture's WSOCK32 and kernel
  imports. It targeted emulator host alias 10.0.2.2 and a loopback-only Mac
  listener on an ephemeral port. With the virtual cable out PID 3614 timed
  out after 21 s. With cable in PID 4012 sent test and received okay,
  NETCHECK PASS. All test traffic stayed local. PID 3164 was a **FAILED**
  probe with an empty payload because adb exec-out discarded stdin. Repeated
  with echo -n piped into nc on the emulator. Removed NETDEMO and both
  programs after comparing their contents and restored the original
  selector. See build/android/menu/{3164,3261,3614,3700,4012}.log and nettest.
* **PASSED** Tray fixes A55 and A56 after the initial failures. Denial left
  the cable, LAN and IP controls usable. Android one-time foreground permission
  exposed the emulator's AndroidWifi entry. PID 4130 displayed Connected,
  the network name and signal bars. Opening and three manual refreshes sent
  four scan requests. Disconnect issued action 3, opened the Android Wi-Fi
  panel and returned to the same PID. Opt-out removed the tray icon without
  changing radio power. Re-enabling showed the row immediately. Device
  Manager showed an Ethernet card and the dial-up adapter with the wireless
  list enabled. Set Internet on, LAN and Wi-Fi off. Shutdown flags=1 code=0
  stop status=0. Emulator stopped. See 4130.log, wifi-ask.png, wifi-denied.png,
  wireless-guest-final.png, wifi-toggle-list.png and android-ethernet.png.
* **PASSED** Offline Gradle assembleDebug with target 36. Compiled
  tools/test_android_network.cpp using clang++ -std=c++20 -Wall -Wextra
  -Werror and ran build/android/menu/test-network. Checked disabled state,
  action handoff, generation changes across removal, stale callback
  rejection and nonwireless action handling.
* **PASSED** S9 guest PID 31001 shutdown status 0. install -r kept
  registry SHA-256, desktop selector and controls. PID 5516 showed Network,
  a LAN IPv4 address, Internet connected, both optional switches off.
  See s9-net-tab.png and 5516.log. Android handles joining networks
  and entering credentials.
* **PASSED** Owner-reported S9 Wi-Fi smoke test. The owner granted the
  requested permission and reported that Wi-Fi in Windows appeared to work.
  **TODO** Verify multiple distinct SSIDs and a game with a physical LAN peer.
## Video desktop resolution

**PASSED** Offline Gradle assembleDebug with JDK 17. API 36 ARM64
AVD, desktop launch with measurement and no explicit size. Confirmed
the default is unchecked. PID 2157 logged 1024x768x32. Selected the
option, cancelled the confirmation and verified the same PID. Confirmed
on the second attempt. Cold PID 2453 reported 1280x1024x32 and kept the
checkbox checked. A double tap at 35,795 reached 41,32 on 1280x1024 mode
and canvas and opened My Computer. One keyboard probe selected FPS by
mistake. Verified the log, cleared FPS, toggled the intended checkbox
by touch and confirmed restart. PID 2971 returned to 1024x768x32. The
launch selector matched the initial bytes. Shutdown status 0. Stopped the
AVD. See ignored build/android/menu/{2157,2453,2971}.log, video-resolution-checkbox.png,
high-mycomputer.png and avd-default-resolution.png.

**PASSED** S9 tablet. Owner closed the previous session. In-place install
kept the registry SHA-256, controls XML and desktop selector. Desktop PID
15102 opened Video unchecked. Checked the box and used the Windows restart
confirmation. PID 15728 booted with desktop selected. Right-click desktop,
Properties → Settings showed 1280 by 1024 pixels at True Color (32 bit).
The 2960 × 1848 panel displayed the 5:4 picture with side margins. Left
Display Properties open for the owner. See 15102.log, 15728.log,
s9-res-video.png, s9-resolution-1280.png and s9-display-verified.png.
Game-specific timing at this size is recorded in the earlier flight runs.
**PASSED** The owner confirmed that the 1280 × 1024 desktop option works
well on the S9 with the build from `34d1311`.

## Xbox controller

**IN PROGRESS** APK verified on the API 36 emulator and S9, physical
pairing outstanding. Windows has one optional device. All gameplay evidence
here used a virtual controller. See the [control guide](../../platform/android/README.md#gamepad-menu)
and [ADR 14](../research/ADAPTERS.md#adr-14--one-windows-controller-per-android-machine).

**PASSED** ARM64 AVD through the Windows DLLs. Disabled at startup
reported zero devices (initial probe). Enabling and reopening the test gave WinMM
1/6/10, DirectInput type 1028 (0x404). PID 2687 logged a diagonal 4500,
buttons 1+3 mask 5, Menu by itself mask 128, and a return to neutral.
View+Menu opened the panel, LB selected Gamepad, Test input displayed
stick and analog trigger values. Flight Stick PID 2968 reported 6/12,
mask 3072 and retained throttle 37191. **FAILED** subtype, see A58.

**PASSED** Flight Stick type 0x304 with JOY_HWS_ISYOKE (3318, 3437).
The API 36 emulator registered a virtual Bluetooth-bus controller through
uinput using Android's 045e:02e0 key layout. Device 14 produced X/Y
56094/11884 and POV 4500. Reopened the probe, reattached under a new ID,
held View+Menu, used LB and two D-pad taps to focus the Windows checkbox
(3568, pad-nav2.png). No extra buttons appeared in the guest. The initial
virtual fixture used generic Linux button codes with an Xbox-specific
product ID. The Android key layout maps 310/311 to View/Menu. Used these
codes and 308/309 for LB/RB. Analog LT/RT and upper-left hat displayed
in Test input. See the disconnect regression below.

**PASSED** PID 3768 maintained the Flight Stick across a process restart,
disconnect, reconnect and device ID changes, using only the descriptor.
Menu preview reached throttle 49170 without changing Windows. After closing,
the guest throttle rose from idle to 18442 and stayed there on removal.
See A59. Java assertion tests and the Android network/provider host test
passed. **FAILED** complete display in joy.cpl Test, see A60.

**PASSED** PID 6423, Windows DirectInput 7. A guest fixture in the
disposable drive used DirectInputCreateA, EnumDevices, CreateDevice,
GetCapabilities, EnumObjects, background acquisition on its own window,
Poll and GetDeviceState alongside joyGetPosEx. Six axes, ten buttons,
one POV. A+B and upper-right returned 3 and 4500. Sticks and triggers
responded, release restored center and the translated device type was
0x404. PID 6500 disabled the controller with the Xbox overlay. PID 6606
enumerated zero on the following cold start. A60 remains open for the
Windows Test page. This fixture uses the regular guest APIs. No changes
to the Windows DLLs or input path are required.

**PASSED** AVD PID 3908, Windows desktop → StarLancer → Game Options →
Control Devices (Joystick selected) → Instant Action. Mission selected
21:28:49, active cockpit by 21:30:08. A virtual Xbox device using the
045e:02e0 layout exercised Flight Stick. A fired the guns and stick
deflections steered during combat. Screenshots pad-game-controls2,
pad-launch6, pad-play-{initial,left,right,idle}, pad-throttle, pad-roll,
pad-full and pad-down. 640×480×16, samples of 21 and 16 displayed FPS at
21:30:24 and :44 respectively. Left the mission and confirmed Quit. Back
on the desktop at 1024×768. Normal Windows shutdown status 0 after 159959
calls, 3908.log. This was an input smoke test with artificial events.
Physical Xbox responsiveness and flight feel are **BLOCKED** on pairing.

**PASSED** Final offline ARM64 debug build installed on the API 36 AVD.
PID 6697 reported WinMM 0 and enumerated 0 before enabling. PID 6888 cold
booted with Flight Stick, winmm 1/6/12, DirectInput 0x304, 6/12/1,
successful acquire, Poll and GetDeviceState. At 21:44 the buttons were
3075 (A+B+LT+RT), POV 4500 and analog triggers 43690/57054. Disconnect
left throttle 8544 and cleared the other inputs. Controller shortcut,
LB, B and profile display worked. Restored the original desktop selector,
removed the AVD-only fixture directory, input injector and pad preferences.
The short test process ends via ExitProcess, guest status 2. See 6697.log,
6888.log and pad-final-config.png under build/android/menu.

**PASSED** S9 SM-X910. Replaced the closed APK in place, verified registry
digest, controls and desktop selector before launching. PID 9633 booted
the existing 1280×1024 desktop. Gamepad was unchecked. Enabled it and ran
control.exe joy.cpl. Game Controllers listed one Xbox Gamepad, status OK.
Selected Flight Stick and pressed Refresh. One Flight Stick appeared with
status OK. Returned to Gamepad. Test input on the tablet with injected
Android events showed buttons A, X and RB, upper-left POV 315° and
triggers 13107/52428. Releasing returned all four stick axes to 32768
and POV to centered. Shut down Windows, status 0. See s9-pad-settings,
s9-pad-win, pad-s9-flight, pad-s9-tilt and pad-s9-zero under
build/android/menu. Physical Xbox pairing and a real in-game stick test
are **BLOCKED** until a controller is connected.

**PASSED** Java assertions for both layouts, radial dead zones, all hat
directions, hysteresis, throttle rate, limits and menu isolation.
tools/test_android_network.cpp verified the pad through Wi-Fi on, scan,
off and removal. The shared SDL guest-device fixture and runtime-content
WinMM translation units passed Clang syntax checks on macOS. Eight
host-device claim cases passed. Linux execution remains **DEFERRED**.

    javac -d build/android/menu platform/android/src/main/java/org/neo98/android/GamepadState.java tools/TestAndroidGamepad.java
    java -ea -cp build/android/menu org.neo98.android.TestAndroidGamepad
    clang++ -std=c++20 -Wall -Wextra tools/test_android_network.cpp -o build/android/menu/network-pad
    build/android/menu/network-pad

## Flight Stick D-pad buttons

**PASSED** The optional layout is off by default. Windows and Android
verification are below. The physical button check is pending.
See the [layout](../../platform/android/README.md#gamepad-menu) and
[repeatable checks](SMOKE.md#flight-stick-d-pad-buttons).

**PASSED** Offline ARM64 debug build and host state/provider assertions
after A61. AVD Windows PID 7139 entered Test input using a virtual Xbox
pad. A + LT + RT + up-left lit 1, 11, 12, 13 and 16. B returned to settings.
PID 7330 cold launched. DirectInput type 0x304, six axes, sixteen buttons,
zero hat objects. Up-right + A + LT + RT returned mask 15361. Down-left
gave 49152, Down alone 16384, release zero. WinMM capability flags 15,
neutral POV 65535. See hat-preview.png, hat-check.png and 7330.log.

**PASSED** Cleared digital triggers and the label changed to 11–14
(hat-14.png). The initial harness sent inputs after the guest
exited and checked the previous log, A62. PID 7667 repeated the input
after a cold launch. DirectInput 6/14/0. Up-right + A returned 3073. Releasing A
left 3072. Down-left returned 12288, Down 4096 and release zero. LT/RT
still produced 56540 on both analog axes. See 7667.log.

**PASSED** Tablet in-place install after the owner released the S9.
The closed guest registry, settings and desktop selector matched across
installation. PID 17699 showed the paired Xbox Wireless Controller, Flight
Stick and digital triggers active. Enabled D-pad buttons 13–16, verified
all three preferences and opened Test input at rest (s9-hat-preview.png).
Owner reported the earlier build seemed to work. A physical button press
with the new setting remains **IN PROGRESS**.

**PASSED** PID 7758 opened the menu with View+Menu, used LB, switched
to Gamepad and closed it with B. No hat checkbox appeared there. The saved
Flight Stick choice remained enabled. PID 7958 cold started with DirectInput
0x404, six axes, ten buttons, one POV. A + up-right gave mask 1 and POV
4500, down-left gave 22500 and release 65535. See hat-pad-back.png and
7958.log. The dedicated emulator is idle. Restored its original launcher,
removed the disposable fixture and cleared only the test pad preferences.

## Android installer and performance integration

2026-12-29 · **PASSED** for the checks below. Merge ac0dea6 joins
e46d75f and origin/neo98-android 3448341. The only conflict was the
handoff. Preserve both the setup instructions and performance evidence.
Local captures are under build/android/perf/merge3448341/.

- **PASSED** · Debug, isolated Debug, Profile, unsigned Release and the
  performance state build passed installer/check_apk.py including all
  73 native aliases. See final/ and [PERF-035](../performance/TRACKER.md#perf-035--passed--installer-integration).
- **PASSED** · Android discovery 32, installer preview 1, ISO 37, time
  zone 5, setup failure 6, release checks 9, boot 4. MacMachineTest
  validation, extraction, rollback and overwrite refusal passed. Setup
  preview and monitor scripts passed including headless QEMU capture.
- **DEFERRED** · Two boot tests skipped. NASM was unavailable for asset
  reproduction and NEO98_BOOT_TEST_ISO was unset for real-media boots.
- **PASSED** · API 36 ARM64 emulator-5580. Probe fix 9bfff56 verified
  two independent floppy → CD → IDE runs with COM1 times of 203/101
  and 206/102 ms. Packaged libvm.so matched regular Debug. The isolated
  installer displayed the ISO confirmation and target directory
  (isoReview.xml). No license accepted or full ISO install performed.
- **PASSED** · Imported Download/Neo98.zip to Documents/Neo98-ISO-Test,
  reached Explorer and shut down with code 0. Updated the isolated APK
  in place and reopened the same desktop through FEX. Confirmed Internal
  D, empty E, resolution, FPS and Vulkan cache controls. Second shutdown
  returned code 0. See zipdesktop.png, relaunch.png, drivefixed.xml,
  video.xml and exit2.log. Removed both temporary apps and disposable
  installation. Original C.registry, SYSTEM.DAT and USER.DAT hashes
  matched before and after. See [A63 and A64](../issues/ISSUES.md).
