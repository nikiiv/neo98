# Android handoff

## 2026-12-30 · Performance and settings merged

Continue on neo98-android. The fast-forward to android-perf-intro at
ba861b9 includes both the local Android history through 0c4cc7a and
the published installer through 3448341. The trees matched at the
merge and the release check passed for all 4,325 tracked files.
The eight settings commits through f7d94c2 are included.
The settings branch was removed locally and on origin.

## Android settings documentation

Maintain the [user guide](../settings/USER.md) and [technical reference](../settings/TECHNICAL.md)
together for every settings change. See the [maintenance rule](../README.md#settings).

## 2026-12-30 · Controller navigation

Installed the [pressed tabs](../execution/TRACKER.md#pressed-menu-tabs--passed-locally) from f49ba4c on the S9. See the [controls](../settings/USER.md#navigation)
and [verification](../execution/TRACKER.md#controller-navigation--passed-locally).
The installed APK matches build/android/perf/state25/nav-pressed/B/cache.apk
(SHA-256 ebf7f6665e3121fb27b6ca38744a0a48ee0204830962ffc075b3303aa52e7bcf).
Verified the existing runtime layout against cache.layout, identical to
exp43/B. Left the Windows desktop session in Machine → Operations for
physical controller review.

## 2026-12-29 · Machine and Gaming pages

Commit ae273c6 added the [synthetic
menu suite](../execution/SMOKE.md#synthetic-menu-test) on top of 4190a4d. S9 updated with
build/android/perf/state25/exp43/B/cache.apk and matching cache.layout,
app closed. Machine opens on Operations. Use Drives for D: and E:,
Gaming → Gamepad for controller settings. Save states is independent.
Use the synthetic checks for regression work. No game input required.

## 2026-12-29 · System settings on android-perf-system-settings

Video is now under System alongside CPU. The private save-state build
again shows Machine restart, safe mode and shutdown. See the [S9
handoff](../performance/HANDOFF.md) and [18 switch checks](../performance/experiments/EXP-041.md).

## 2026-12-29 · Installer merged into android-perf-intro

Merge ac0dea6 includes the Android ISO setup from 3448341. The standalone
API 36 probe and isolated machine labels are fixed. See [integration
checks](../execution/TRACKER.md#android-installer-and-performance-integration)
for the emulator results and exclusions. The S9 was left untouched.

## Combat profiling

See [active handoff](../performance/HANDOFF.md) before using the S9.

## 2026-12-29 · Install from ISO on Android

An English Windows 98 SE ISO in Downloads reached the S24 Ultra desktop
without interaction after confirmation. The test machine in
`Documents/Neo98-ISO-Test` reopened after a clean shutdown. A separate
run verified live QEMU output and rotation during file preparation.

The local branch integrates the desktop setup helper at `e01057f`.
The [installer APK](../../platform/android/installer/README.md) uses the desktop
conversion modules and native QEMU children on the device. It also keeps
the Mac ZIP path. The [device plan](../planning/ON_DEVICE_SETUP.md) records
the ARM64 boot, conversion and recovery results. Keep using the separate
test package and destination on the S24, where an original machine already
exists.

## 2026-12-27 · After Stage 8

Resume at `c823c58`. Mac ARM64 emulator Stages 0–8 PASSED. Phone Stages 0–7 PASSED plus one full
timed round. Five continuous minutes of steering and firing PASSED on the
emulator. Phone 130 s at 59.57 posts/s then timed out to menu. Each guest
exited, relaunched and exited normally. Owner confirmed timed rounds and
observed correct graphics. [Run and commands](../execution/TRACKER.md#stage-8)
and [decisions](../research/ADAPTERS.md). A29 and A30 PASSED.

## 2026-12-28 · Galaxy Tab S9 Ultra

[Timed combat PASSED](../execution/TRACKER.md#galaxy-tab-s9-ultra) on Adreno 740
with FEX and Vulkan. PID 23138 exited from the guest. PID 30207 cold
started and reached the menu. This run used direct launch with
measurement enabled. Check process state before staging or switching targets.
Timed flight posts averaged 59.63/s over 110 seconds. A31 still applies.
The owner ended the previous Mali tablet work. See A37 and A38.

## Tab S9 Ultra · Desktop size test

[Resolution tests](../execution/TRACKER.md#galaxy-tab-s9-ultra--flight-resolutions)
PASSED on Adreno 740. The tablet now runs the debug APK supporting the
optional fifth launch line for a Windows desktop size. Both timed rounds
ended normally. Device INI and launch files were restored and compared
byte for byte. Use the private backups under build/android/tab-s9/resolutions
only for the corresponding tablet. The desktop dimension override ends
when the selector is replaced. See [the launch instructions](../../platform/android/README.md#fullscreen-games).

## Tab S9 Ultra · On-screen rates

Testing stopped by owner request. The game exited with status 2, the
640×480 INI remains restored and the direct selector includes measurement
and fps. Launching the primary icon will show the counter. See [the HUD
verification](../execution/TRACKER.md#android-on-screen-frame-rates).

## Tab S9 Ultra · DirectInput and idle display

[Input and display PASSED](../execution/TRACKER.md#relative-input-and-foreground-display)
on the attached tablet. This test used direct game
launch with measurement and FPS enabled. Check focus and guest status
before input or changing launch modes. In an exclusive title swipe to steer,
lift and tap to click at the game cursor. Mouse motion remains absolute for
desktop USER. Windows display idle settings are independent of Android.
The temporary headless desktop emulator was shut down after guest exit.
A41 and A42 include the original reproductions.

## Exclusive pointer capture on the Tab S9 Ultra

[A43 capture and release PASSED](../execution/TRACKER.md#exclusive-game-pointer-capture).
Desktop uses normal absolute mouse input. Game PID 12628 used the direct selector. The owner confirmed natural travel.
Leave tablet input to the owner. The cover has a portrait sensor (A44).
The new build rotates the pad and doubles its travel. See [A45 verification](../execution/TRACKER.md#captured-touchpad-gain).
Physical stroke and click packets PASSED. Owner feedback PASSED. Check the current
Android capture owner with dumpsys input.

## Tab S9 Ultra · Boot to Windows

The owner selected desktop startup. PID 13642 reached Explorer at 1024×768
with pointer capture released. Launch the game from the StarLancer shortcut.
Keep the tablet in desktop mode. FPS, measurement and refresh settings stay
enabled. [The AVD verified normal game exit to the same desktop](../execution/TRACKER.md#tablet-desktop-startup). The owner is using the tablet. Check focus before assuming control.

## Tab S9 Ultra · Current display build

[Desktop text PASSED](../execution/TRACKER.md#desktop-text-scaling). The
owner requested a restart. PID 18501 cold-launched Explorer on the
physical tablet. The private selector remains desktop. The installed
APK uses coverage filtering on fractional desktop enlargement. DirectDraw
exclusive modes keep point sampling. Leave controls to the owner.

## Current S9 Ultra build · Immersive Windows desktop

[A47 PASSED](../execution/TRACKER.md#immersive-guest-window). PID 20905
replaced the desktop scaling build on the tablet. The owner has control.
The desktop starts fullscreen with both edges available for taps. Swipe
from an edge to reveal Android controls. See A48 for the separate AVD
override test. The test emulator has been shut down.

## Samsung Alt+F4 · A25 DEFERRED

The tablet reserves Alt+F4, including with a focused immersive window.
On the stock emulator left and right Alt+F4 closed My Computer in the
same desktop session. [A25 details](../execution/TRACKER.md#guest-altf4).
Do not treat activity destruction as a Windows exit shortcut. It can also
be caused by a configuration change. The owner deferred further changes. Use the guest window close button.

## Current S9 Ultra state · Shared Windows drive

[A49 and A50 PASSED](../execution/TRACKER.md#mac-zip-import-and-shared-storage).
The owner asked for a fresh install from a Mac ZIP. Windows runs from
Documents/Neo98 on primary shared storage. Verified the live drive in My
Files and cold boot PID 15896. The tablet is available to the owner.
Keep session writes and the ZIP off Git. The machine is user-maintained.
The app has the owner-granted Android all-files permission. No private
installation migration path in the launcher. See [setup](../../platform/android/README.md#install-from-a-mac-zip).
The isolated emulator has its own test import. Check files/machine.path
before choosing between public and old debug fixtures.

## Local state

Work only on the sibling Android branch. The private import verified 4224
files and the registry before execution. Both staged copies now have
independent journals and user writes. Keep the existing signing key and
use install -r for upgrades after guest shutdown. Clearing data, wiping
the AVD or uninstalling discards this state. The AVD was left at
direct game launch. On the phone the main profile now uses desktop launch.
Verified files/launch contained desktop, the cold start logged mode=desktop
and the Windows desktop appeared. The clone has separate storage. See the
[private installation paths](../../platform/android/README.md#private-installation).
The Android planning documents and the Stage 0 emulator
screenshot belong in the repository. The source exporter omits them.
Build and validation instructions live in platform/android/README.md.

## Resume

1. Read the [tracker](../execution/TRACKER.md) and [issues](../issues/ISSUES.md).
   Keep build/android local. It contains PID logs, captures and timing files.
   Use [the host commands](../../platform/android/README.md) to regenerate
   dependencies including the secondary segmented CPU. The normal probe
   mode is selected via launch.py probes on an idle AVD. Restore the desired
   private guest with launch.py afterward.
2. BLOCKED A32. On an available Linux host build desktop and Android from
   the same revision. Repeat against the ARM64 Mac AVD over private ADB.
   Keep the installation on the devices. BLOCKED A22 needs a desktop
   graphics device visible to the test process for the scene comparisons.
3. DEFERRED hardware five minutes A31, 16 KiB page
   validation, save-state support A16 and concurrent DOS slots. Timed
   combat without extending the round met the owner's functional goal.
   Preserve focus and process checks when sending input. ADB simulated
   held Android keys. Physical keyboard latency remains unmeasured.

## Superseded checkpoints

Stage 4 PASSED on the Mac emulator. [Tracker](../execution/TRACKER.md)
and [A05, A17](../issues/ISSUES.md). The closed installation was copied
once and compared by SHA256 (4224 files). All guest writes are in the
debug application's private files/machine. Never overwrite this import,
install a differently signed APK, uninstall, clear data or use cold-boot
wipe. adb install -r preserved the private journal.

Resume Stage 5 on emulator-5580 with the same application and debug key. Use
[build and launch](../../platform/android/README.md). The process was stopped
after normal shell exit. The desktop selector is still in files/launch.
Stage test fixtures in their own private directory and keep the original
source drive out of all host test commands. API 36 ARM64 image, host GPU,
4 KiB. Direct and shell Notepad evidence is under build/android/stage4*.

USB reconnected. [Physical acceptance through Stage 4](../execution/TRACKER.md#usb).
Private writable desktop and Notepad files exist on both devices. Keep the
separate test journals intact across debug upgrades and lock operations.
A18 and A19 are in progress. Never embed credentials or personal screenshots
in Git or the release bundle.

Stage 5. A18/A21 fixed on both targets. Recheck A23 after FEX rebuild.
Use the private PORTTEST folder, --measure and --guest-hz. The desktop
Metal probe currently has no device. AVD guest exited from GRID via Escape.
The USB guest crashed on the external CPUID query. See the Stage 5 run record.
Stage 5 Android scenes and external triangle PASSED. Mac baseline A22
BLOCKED. Stage 6 grid runs on both. CLEAR3 on emulator failed A27, saved
state requires implementation in shared Glide. Update the APK with install
-r after verifying the process has exited. Use opt-in measurements.

Stage 6 Android PASSED including test00 with the original console and
closed via key Q on both devices. A27 resolved in shared Glide. Executing
Stage 7. Both selectors use private fixtures. Source mirror remains independent.
DirectX commit 38bcc74, FEX 7349777. See tracker and A22 for desktop gaps.

Stage 6 commit 4846b66. Stage 7 single-box PASSED on both. Stage 8
IN PROGRESS. A29 stopped the emulator early. See flight-intake.log.
Next recheck the launch with the pinned segmented engine built. The phone
ended TONE normally and its earlier selector is COM. Private content remains
outside Git. A22 desktop GPU and A01/A02 Linux repetition outstanding.
## Android Machine panel · IN PROGRESS

D installation support passed on the tablet. The first debug build of the
panel ran on the dedicated API 36 AVD. See A51 and the [overlay
run](../execution/TRACKER.md#android-machine-overlay). Save test captures
in ignored build/android/menu. Preserve the shared installation on upgrade.
## Android Machine panel · Device handoff

The Tab S9 Ultra is at the Windows desktop, PID 16903 at verification.
The owner can test three fingers, Back or Ctrl+Alt+M. No selector change.
Check activity and foreground before further input. AVD powered down after
restoring the desktop selector, display settings and Internal D, with E
empty. Test fixture media removed. See [the overlay verification](../execution/TRACKER.md#android-machine-overlay)
for pending manual checks and [ADR 12](../research/ADAPTERS.md#adr-12--android-machine-controls-and-guest-lifetime)
before changing restart. Do not reuse session providers across boots.
## Three-finger reliability · A53

The updated S9 is on the desktop, PID 24433 at verification. The owner
confirmed that the three-finger tap works much better. Check foreground before interacting. The menu opens on the
third fingertip. Both overlay checkboxes were off on the tablet before
upgrade. The owner can also use Back. See the [touch regression](../execution/TRACKER.md#android-machine-overlay).
The emulator is off with the normal selector restored.
## Optical media · AVD

[Read and remount](../execution/TRACKER.md#optical-media--bincue) passed
for a data BIN/CUE. Windows read the file in Notepad. E is empty, the
desktop selector is restored and the emulator is off. Audio tracks remain
untested.
## Secondary input · A54

Tablet at Windows desktop PID 28565. The owner is testing physical
accessories. Check the [input evidence](../execution/TRACKER.md#secondary-clicks)
before another restart. Use the existing install, keep the desktop selector
and preferences. The emulator has stopped after clean guest shutdown.
## Video · FPS overlay

Tab S9 at the desktop PID 31001 when last checked. FPS is off. Open
Machine with three fingers or Back, choose Video and check Show FPS counter.
Close and wait one second. See [rate checks](../execution/TRACKER.md#video-tab-and-live-fps-controls).
The selector is still desktop. The emulator has shut down cleanly.
## Android Network

The owner granted the requested permission on the S9 and reported
that Wi-Fi in Windows appeared to work. Android Settings handles protected
access points. The existing macOS image has the hardware tray utility.
See [ADR 13](../research/ADAPTERS.md#adr-13--ethernet-transport-and-windows-wireless-visibility)
and [device evidence](../execution/TRACKER.md#android-network-menu).
AVD stopped after status 0 with the fixture removed. Test a real LAN
peer and multi-network scan when supplied. No changes to the Mac image.
## Desktop resolution · Video

At verification the S9 is running PID 15728 with Display Properties open.
Video → Use 1280 × 1024 is checked. Close the dialog and clear the box in
Video, then restart Windows to return to the registry setting. Check
foreground before testing. The desktop selector is intact. The AVD is off
after returning to 1024 × 768. See [display checks](../execution/TRACKER.md#video-desktop-resolution).

## Xbox controller

The S9 has the verified APK. Windows shut down cleanly, PID 9633. Gamepad
is enabled with ten buttons and the desktop launch selector. No physical
controller was connected during verification. The AVD is idle with its
original desktop selector restored. The disposable C drive fixture was
removed. The original host installation was never used as a write target.

Next, pair a physical Xbox pad in Android. Open Gamepad → Test input.
Check View/Menu separately, the 500 ms chord and both trigger axes. Confirm
the unique device, sleep and reconnect with the same Windows ID. Select
Flight Stick and open StarLancer from the desktop. Test sustained pitch,
roll, rudder, idle-to-full throttle, trigger threshold and firing. Close
the game and switch back to Gamepad. See the [guest and device runs](../execution/TRACKER.md#xbox-controller)
and open A60 in the [issue log](../issues/ISSUES.md). The Windows Test
property page shows only X/Y on the AVD. DirectInput polling and WinMM
returned all controls. The physical Bluetooth check is BLOCKED on pairing.

## Flight Stick D-pad buttons

S9 owner released the tablet for the update. The new APK opened the existing
desktop in PID 17699 with the paired Xbox Wireless Controller selected.
Flight Stick, LT/RT buttons and D-pad buttons are on. Left the tablet in
Test input for the owner. Check the current guest state before any work.
The latest [controller evidence](../execution/TRACKER.md#flight-stick-d-pad-buttons)
supersedes the previous S9 state. The remaining check is physical presses
and diagonals on the paired controller. Use Gamepad → Test input. Up-right
should light 13 and 14 and releasing should clear both. B returns to the
settings. Reopen games after changing the Windows button count.
