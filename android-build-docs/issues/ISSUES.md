# Issue tracker

## Performance

[PISSUE-075](../performance/ISSUES.md#pissue-075--medium--passed--missing-machine-power-actions) · PASSED.
Restored the missing restart, safe mode and shutdown controls in the private build.

[PISSUE-001 onward](../performance/ISSUES.md) tracks combat measurement and runtime defects.
[Writable lock study](../performance/experiments/EXP-008.md) identified the guest synchronization that makes color CPU-visible. See [fixed controls](../performance/reports/LOCKS.md).

All items start as open research risks. Record observed failures with a run link, reproduction steps and impact. Close only with evidence from the [tracker](../execution/TRACKER.md).

| ID | Risk | Closure evidence |
| --- | --- | --- |
| A01 | Linux execution host undecided | Select GitHub runner or supplied Linux box. Show a Linux build and a private remote emulator test without uploading the machine folder |
| A02 | Desktop build assumptions leak into Android | Clean builds from one commit on both hosts, no X11 or Mach dependencies in Android APK |
| A03 | FEX memory and signals depend on Darwin | App-process translation and fault tests pass with recorded host page sizes |
| A04 | Xlib presentation and Linux shaderc loading | Runtime shader and fixed pipeline both render correctly after surface recreation |
| A05 | Copying an active machine can desynchronize drive and journal | Stage a closed-machine copy, verify both launches, confirm writes remain private and reset works |
| A06 | External sample may require newer Windows imports or SDK helpers | Reproducible x86 builds with desktop baselines and Android comparison for each API |
| A07 | DOS core isolation and dynamic loading | Verify packaged core, teardown, repeated launch and keyboard plus VGA probes |
| A08 | StarLancer may require additional media or settings | Document desktop prerequisites and complete the timed fight on each target |

### A09 · Stage 1 configuration · High · PASSED

Run assembleDebug with AGP 8.10.1. Expect a debug APK. First evaluation
failed on buildStagingDirectory in externalNativeBuild. Moving the property
under cmake allowed configuration. Resource linking then failed to resolve
aapt2 because the plugin repositories only cover plugins. Added Google Maven
to dependency resolution. Clean assembleDebug ran 37 tasks and the lifecycle test passed twice. See [Stage 1](../execution/TRACKER.md).


### A10 · FEXCore cross configuration · High · PASSED

The pinned CMake system list rejects Android. Configure the patched sources
with the NDK toolchain, arm64-v8a and android-36. Expected a core-only build.
The system allowlist and Linux user-mode targets in the Darwin patch require
a platform boundary for Android. Record the first configure diagnostic below.


A10 reproduced with r28c after setting native API 35. CMake stopped at
CMakeLists.txt:65 with unsupported system type Android. Adding Android to
the core-only platform list passed generation. Full archive build pending.

### A11 · Native API selection · Medium · PASSED

Explicit android-36 in standalone CMake failed with r28c and r29. Both SDK
meta/platforms.json files specify max=35. The expected NDK configure step
passed with android-35, also observed in the Stage 1 Gradle CMake cache.
The app still targets and requires API 36.

### A12 · Bionic and libc++ compatibility · High · PASSED

Build FEXCore with NDK r28c after A10. Expected static libraries. Observed
missing valloc, __sincos and std::atomic_ref. Bionic has memalign and sincos.
The r29 libc++ sysroot includes atomic_ref.h. Retry with r29 and adapt the
two libc calls for Android.


A10 and A12 **PASSED** for the Mac cross-build. The SDK Ninja linked all
pinned targets with r29. The resulting shared library ran the [Stage 2
probe](../execution/TRACKER.md) in the app. A03 remains open for other page sizes.


### A13 · Darwin CPU services · High · PASSED for private mappings on 4 KiB

Compile tools/host_fex_cpu.cpp against the NDK after building the core.
Expected a reusable CPU. Clang stopped at mach/mach.h. The Apple adapter
depended on Mach remaps, Darwin ucontext and JIT write scopes. Android now
uses sparse memfd views, auxv and Bionic signal records. The protected-store
test recovered in the app and the retry wrote the correct bytes. See A03
for remaining validation. Shared section aliases still need guest tests.


### A14 · Linux presentation dependencies · High · PASSED on Mac emulator

Include the original Vulkan provider in the Android build. Xlib and DRM
headers and desktop shaderc paths prevent Android use. The Android surface
adapter now supplies ANativeWindow and uses the SDK's static shaderc.
Shared rendering, swapchain, sync and readback passed the [Stage 3 fixture](../execution/TRACKER.md#stage-3).
Linux runtime coverage remains TODO.


### A15 · Guest runtime on Bionic · High · PASSED for Win32 launch

Build the host runtime object list with the NDK after generating the API
table. Expected shared runtime objects. x86_state_fields.cpp assumed the GNU
STL on Linux and the Linux mapping helper required x64. With those corrected,
x86_app.cpp used glibc malloc_trim. Use libc++ layout selection and file
backed shared views on Android. Rebuild and verify guest launch. State save
and restore are outside this run and require the Android heap ledger.


A15 compile and link PASSED after the Bionic patch. See [Stage 4](../execution/TRACKER.md#stage-4).
The NDK socket adapter uses SIOCATMARK where sockatmark is unavailable.

### A05 · Source is open · High · PASSED for staging

Run stage_machine.py against the dedicated emulator. Expected an exclusive
read snapshot with the registry journal. The helper stopped before traversal
with contention on C.host-lock. lsof identified the desktop application on
the descriptor with an exclusive write lock. Stage 4 direct launch, desktop,
persistence and all dependent checks require closing the session normally.
User input requested. Do not copy the PID file or bypass the lock.

Reproduced with a temporary lock and marker bytes. Busy lock produced no
archive bytes. Released lock allowed the private transfer and SHA256 journal
verification, followed by cleanup. The actual source remains busy. See
build/android/machine.log. Retry after shutdown and check the matching
journal, drive hashes and both real launches before closing this issue.

### A16 · State persistence · Medium · DEFERRED

Build the state reader on Android. The Linux backend uses the desktop
allocation ledger and the main executable's segments. Bionic has no desktop
ledger and the application runs in a shared library. Unknown allocations are
reported as unknown. Guest journal persistence uses RegistryFile separately.
Before enabling saves, implement a Bionic allocation record and library
identity and exercise a full round trip.

### A17 · Desktop shutdown returns to the shell · High · PASSED

Launch desktop and choose Start, Shut Down, Shut Down, OK. Expected native
guest termination and registry flush. Actual PID 2454 returned to the
desktop with no stop log. Direct Notepad closed normally. The shared USER
ExitWindowsEx provider requires a SessionEndHook. Linux registers a host
hook in the window loop. Android had none. Connect the same hook and
session-commit condition, then repeat. Reboot and DOS restart need their
own dispatch later. Private screenshots stage4-shutdown-dialog.png and
stage4-shutdown.png under build/android.


A05 snapshot now PASSED. The user closed the desktop host. Existing
C.host-lock accepted exclusive flock. Snapshot and emulator journal SHA256
matched, along with every file under C. Direct and desktop launch, keyboard,
pointer and persistent private writes are in [Stage 4](../execution/TRACKER.md).
A17 tracks desktop exit independently.


A15 Win32 launch PASSED on both launch paths. A17 PASSED upon repeating
after the adapter subscribed to the same USER end event as the Linux host.
PID 2649 recorded desktop start, flags 1, code 0, 125035 calls, zero reported
error text and the activity finished. Reboot dispatch remains a later task.
See [launch acceptance](../execution/TRACKER.md#stage-4--intake-resumed).


### A18 · DirectDraw 120 Hz blank pacing · High · PASSED

Compile the existing flip pace fixture and direct-launch on the ARM64 AVD.
At guest 60 Hz, 120 flips used 2000 ms and 120 blank pairs 3807 ms.
At 120 Hz, flips used 1200 ms and blanks 3807 ms. The repository test
requires both intervals at 120 Hz below 75 percent of those at 60.
Monitor report matched each request. The Android worker repaints a full
software surface in the same loop that pumps the guest. Check time in
frame publication and guest deadlines. See 2970.log, 3032.log under build/android.

### A19 · External D3D sample compatibility · High · PASSED

The Microsoft Vertices fixture built with the Universal CRT produced an
import failure in the Win98 loader (PID 3094). llvm-objdump found api-ms-win-crt
imports from memcpy and memset. Supplying these from the startup shim fixed
binding. The unmodified wide-window build exited after 1155 calls, zero GPU
draws (PID 3174). Expected a blue window and interpolated triangle. Test the
ANSI entry points independently and keep the sample's actual D3D calls intact.

### A20 · Renderer metrics type · Medium · PASSED

Build with backend name logging in guest.cpp. Forward declaration was enough
for registration but not Name(). Include gpu_backend.h explicitly. The APK
rebuilt and PID 2970 logged the active Vulkan provider and 121 guest presents.


### A21 · Slow debug publication · High · PASSED

The no-sync fixture in the repository expects six consecutive guest samples
after warm-up between 45 and 62 Hz. Run the Direct3D demo with plain,
nodxt and novsync at 60 Hz. PID 4536 measured 41.0–43.3; regression FAILED.
The debug application, renderer and runtime compile commands have -g without
optimization. A18 vertical-blank waits can also be held up by USER rendering
on the shared pump. Try the normal desktop optimization level with the debug
symbols intact. Repeat both rates and the full scene suite.

### A22 · Desktop graphics reference · Medium · BLOCKED

Use the Mac FEX probe against the private clone. Both a writable private C
and a RAM overlay stopped on Z-buffer creation 0x88760233 (no Metal batches).
The repository runner additionally failed reading the fixed font generated
from a clean tree. Android uses session.Start and drive C.'s own font.
Investigate display backend initialization on Mac. Reference comparison
pending. Only compare scenes when the guest reports actual device creation.


A18 resolution. PID 5079 showed 15–18 ms between adjacent callbacks despite
the 1.2 ms blank. The host blocked in window publication. One worker now
owns the native buffer and takes the newest pending USER snapshot. Android
joins it before releasing the surface. 120 blanks took 1999/1008 ms at
60/120 on the AVD and 2000/992 on USB. See dd-present.log and physical/usb-dd.log.

A19 resolution. The freestanding entry and ANSI window adaptation produced
a blue clear and interpolated triangle, 143 Vulkan draws and 1,591 translated
blocks on AVD PID 6407. External phone run tracked separately in A23.
A21 resolution. -O2 with debug information and the asynchronous presenter
retained 60 Hz after warm-up on PIDs 5391 and 18257. See the 500 ms fps
lines. Unoptimized and optimized runs remain available for comparison.
A22 BLOCKED. Standalone Swift Metal probe MTLCreateSystemDefaultDevice()
returned nil even outside the build sandbox. Keep desktop images marked failed.

### A23 · Physical CPUID brand query · Critical · PASSED

Direct launch VERTANSI.EXE twice on USB. Both processes (19438 and 19584)
crashed at the same offset 0x9d9198 about 220 ms into execution. Expected
the D3D9 triangle. The NDK symbolizer maps the strlen caller to FEXCore
CPUID.cpp:1137, brand leaf 80000002h. The Android adapter registers one
MIDR but the hardware scheduler returns physical core indices. The leaf
indexes a single entry with that value. Keep the existing uniprocessor model
and map host migrations to APIC 0. Verify the in-app CPUID probe and repeated
real device runs. Local physical/*-trace.log and usb-vertices*.log.

Rebuilt from a new dependency stamp. Two separate cold launches on USB
(PIDs 20630 and 20783) produced 11336 colors over blue. PID 20630 completed
169 Vulkan draws and 1600 translations. Both closed via title bar with status 2.
AVD probe PID 6949 returned a nonempty brand, one core, APIC 0 and matching
Vulkan frames through resume. AVD guest PID 7364 also exited normally.

### A24 · CPUID regression fixture isolation · Medium · PASSED

Run smoke.py after inserting a brand query before the protected alias write.
PID 6848 reported a valid brand but the alias test expected the previous EAX
value 7. Moving the store after unmap then failed on PID 6900. The probe now
preserves the brand in ESI without a scratch page after teardown. PID 6949
reported both results, read-only fault, alias checks and native probes PASS.

### A25 · Host takes Alt+F4 before guest dispatch · High · DEFERRED

Send Alt+F4 via adb keycombination after triangle launch. PID 20007 stopped
with status 1 and two windows. Expected exited status 2. Two title-bar taps
on separate reruns produced normal process exits. Check modifier dispatch,
focus and surface teardown before relying on that shortcut.

2026-12-28 · Owner reproduced on Tab S9 Ultra. Open Explorer, use the
cover Alt+F4. Expected the active guest window to close. Android removed the
whole task (wm_finish_activity remove-by-pid at 15:16:24 and 15:16:50,
tasks 88 and 90). PID 20905 logged guest stop status 1 with 83 windows.
The tablet dumpsys input registers KEYCODE_F4 plus modifier 2 as gesture
1106, allowCaptureByFocusedWindow=false. The focused NativeActivity
cannot process a shortcut consumed before its queue. Hardware scope and
platform support for earlier key filtering require investigation.
The owner deferred further work. Use the Windows title-bar close button
or the program's Exit command on the tablet.

### A26 · External Glide test00 imports · Medium · PASSED

Build with LLVM-MinGW and run the test library against Win98. PIDs 7563
and 7649 failed PE import binding. Loader measurement in PID 7735 identified
MSVCRT strupr. Desktop reference additionally found no Glide GPU on this
host. Use the existing native provider by the repository's Glide ordinals,
a Win98 CRT import definition and a local ASCII uppercase shim. PID 7814
opened the real upstream window and advanced on Space before A27.

### A27 · Glide context switches · High · PASSED

Run test00 with the original tlib console, then press Space. PID 7814
stopped with status 3, GLIDE2X.DLL grGlideGetState unimplemented. Expected
a blue frame, a text overlay and key exit. src/glide_context.cpp explicitly
routes both opaque state functions to Unsupported. Implement the two
exports in shared code, check copied and nested blocks and rerun test00.

Glide2 state is a 312-byte opaque guest block. Encode pixel registers, both
TMU bindings, clip, blend and depth state in the shared driver. Flush on
restore and reconstruct the scaled bindings at the next draw. Upstream
console on the unchanged test00.c with tlib.c rendered blue and white on
both devices. AVD PID 8439 passed nested saves, copy and reuse, exact grid
comparison and all three region/lock readbacks. See Stage 6.

### A28 · DOS shutdown check · Medium · PASSED

Run PROBE.COM G, then send three ordinary keys. PID 8556 stayed at zero
displayed frames after mode 12h. Expected job exit and an idle host. The
private default PIF leaves a Finished window after normal DOS termination.
Guest capture dos-finished.png confirmed the title. Close the finished box
with its own title bar. Status 2 on PID 8556, 8877 and 23207. After the
AAudio change the last two logged code 0 crashed 0 before Close. The test
must check the program exit and the session exit independently.

### A29 · Game startup fails with CPU resource error · Critical · PASSED

Direct launch installed Lancer.exe from the staged installation with
--measure. AVD PID 9012 stopped at 168 ms, 4610 calls, 3 windows, 1495
translated blocks and no draws. Expected the intro and action menu.
The shared dual engine requests Unicorn on a far return into an LDT or
on a restored 16-bit context. Android excluded its factory and Second()
then reports Resource. Check the same launch with the desktop secondary
engine built from the pinned x86 tree. Distinguish this case from FEX
initialization and live CPU slot exhaustion. See flight-intake.log.


Rebuilt with the desktop secondary factory and pinned x86 engine. PID 9077
reached the title. AVD 9550 and USB 25600 reached controlled combat and
normal guest exits with FEX and Vulkan. See [Stage 8](../execution/TRACKER.md#stage-8).

### A30 · Fullscreen touch hits the wrong menu item · High · PASSED

Open the game after the desktop is configured at 1024×768. Tap the action
entry in 640×480 mode. A contact should select the highlighted row. Early
runs hit another item or missed the click. Input used the canvas dimensions,
and exclusive polling could consume both button edges in one batch.
Reproduction and fix in [ADR 6](../research/ADAPTERS.md). The measured guest
coordinates now track the current mode. Both devices selected Instant Action,
Quit and confirmation via touch. AVD 18273 also launched from a desktop icon
and completed shell shutdown. See 9550.log and physical/25600.log.

### A31 · Timed round ends before a five-minute phone measurement · Low · DEFERRED

Fly a round on the phone without enough kills to earn extra time. Expected
a 300 s continuous timing sample. The countdown expired after at least
130 s under control and the guest returned to the menu. The owner confirmed
the game rule and visually accepted play. See physical/flight-25600-check-156.png
and -164.png. Five minutes of hardware data remain unmeasured. The AVD met
the wall-clock duration. Keep killed, timed out and crashed outcomes distinct.

### A32 · Linux repeat unavailable · Medium · BLOCKED

A01/A02 require a Linux host with the Android toolchain and a private path
to the ARM64 emulator. Local inventory found a stopped ARM64 Colima profile
and no running Docker endpoint or configured Linux test machine. This leaves
Linux desktop compilation, Linux debug APK creation and replay unverified.
Use a provisioned Linux host, build the same revision and repeat the tracker
on the private emulator. Keep the drive and registry on the Mac and device.

### A33 · Shell exit misclassified by direct-launch check · Low · PASSED

Run the desktop shortcut, return to Windows and use Start → Shutdown. The
local test expected status 2 for the direct process and flagged status 0.
The shell requests end of session. Validate the session event and stop line
together. shell-final.log and 18273.log show flags=1 code=0 and status=0,
empty error, followed by process termination.

### A34 · USB input driver outlived guest · Low · PASSED

Keep the focus-guarded combat sampler running after the round. Exit the game
from the menu. The next key failed its foreground assertion, as intended
after the activity stopped. The driver had been scheduled for a longer round.
Check the PID log before classifying a harness failure. physical/combat-usb.log
and physical/25600.log show the guard and normal exit. The new process in
physical/31335.log reached the menu and exited normally again.

### A35 · Android documentation omitted from branch · Medium · PASSED

Stage the Android tracker, supporting Markdown and stock emulator capture
and run the staged release check. Expected publishable project documents
to pass. The original checkout allowlist rejected the folder and screenshot.
The link scanner also read the suffix of the directory as a docs reference.
The tracker printed a graphics handle that resembled a code address, and
the README linked to an untracked glossary.

The checkout checker now accepts Markdown here and the one approved Stage 0
capture. Raw references to docs still require a valid path. The README
defines launch terminology directly and the tracker records the handle in
decimal. The source archive retains its original scope. The regression test
failed before the change with seven findings. All nine checkout tests and
thirteen exporter tests passed after the fix. See tools/test_release_check.py.

### A36 · Source archive lacks referenced documents · Medium · BLOCKED

Run tools/export_release.py with a fresh empty destination. Expected a
self-contained source tree. Validation reported 225 missing link findings,
including docs/UPDATES.md from the release workflow and docs/HOST-DRIVES.md
from ARCHITECTURE.md. The exporter selects only three general Markdown
guides under docs. A temporary export comparing the same files with all
three tools restored to the pre-A35 revision produced the identical list
of 225 findings. The source archive omits the Android planning folder.
Resolving the existing links requires reviewing which desktop references
to ship. The full Git checkout passed its separate check.

### A37 · Vulkan unavailable on the earlier Mali tablet · High · DEFERRED

The previous SM-X820 ran the same measured game build in software.
Expected the shared Vulkan adapter. PID 31179 logged gpu=none and zero
draws and submissions throughout combat. The Mali capability query showed
the required clip-distance feature disabled. See the feature filter in
tools/host_vulkan.cpp. A second launch in PID 18756 repeated the result.
The menu stopped responding to Quit after the first timed round (A38).
Owner ended tests on that tablet. The S9 Ultra control run selected
Adreno 740 and advanced Vulkan counters. Keep the two device results separate.

### A38 · Unresponsive menu after the earlier software round · Medium · DEFERRED

On SM-X820, let the timed round expire, continue the input loop after return,
then use the Quit target. Expected a confirmation dialog. Guest button edges
were logged while the menu remained still. Home and resume did not restore
it. Android Back ended the activity with status 1. A fresh process reached
the title, confirmed quit and exited with status 2. Suspected guest menu
state or pending input after timeout. Root cause unconfirmed. See local
build/android/tablet logs 31179 and 18756. The S9 test stopped injected keys
before timeout, then reached confirmation and exited normally.

### A39 · Android guest cannot select a 1280×1024 desktop · Medium · PASSED

Launch a Windows guest requiring a 1280×1024 display on Android. The common
driver enumerates its fixed modes up to 1024×768 and the size offered by
the host. The Android launch selector originally passed no host size.
The stored desktop was 1024×768 on the Tab S9 Ultra. Screen size in the
game INI alone cannot register the additional driver mode.

Exposed the shared host desktop option at Android startup. With 1280×1024
selected, the guest logged a 32-bit desktop at that size, a 640×480 menu
and a 1280×1024 16-bit mission. Android logs in build/android/tab-s9 show
PID 8815 switching to the requested mode with live Vulkan draws. The host
overrides the session size without editing Windows registry records.

### A40 · Layer name filter on Samsung · Low · PASSED

Collect Android presentation times during Instant Action on the tablet.
The test helper initially required the VRI prefix. The tablet exposes
a NativeActivity layer containing the package and process ID without that
prefix. The first collector stopped before the timing window. Selecting
the active layer by package and PID recovered raw timestamps before
combat in the first test. The next run used the corrected filter directly.
See combat-32492/presents.txt and combat-8815/presents.txt in build/android/tab-s9.

### A41 · Exclusive game motion jumps with the tablet cover · High · PASSED

The Windows desktop tracks normally. In a game acquiring the mouse
exclusively, move the S9 Ultra keyboard cover or swipe on screen. Expected
a proportional step. A sample at 365,201 was interpreted as +45,+1 on
contact before a ten-pixel move. USER stays at 320,200 during exclusive
polls. The old adapter subtracted that position for every motion event,
so later samples repeatedly included the accumulated offset. DinputPointer
sums the host steps. The sensitivity therefore varied with event rate.

Initial PID 21764 reproduced the old baseline, PID 25600 tracked movement
from the Android packet instead. PID 26896 moved the actual guest cursor
by the controlled swipe and exited with two guest clicks. The cover
enumerates as MOUSE | TOUCHPAD. Android uses MOUSE on hover. See local
tab-s9 device logs, preSmall.png, pointSteps.png and active-check26896.png.
The first revision still emitted +205,+172 on an off-center stationary
screen tap, even though no jump occurred when moving the cover. Removed
the aiming step on release. The final activity treats a game tap as a
stationary click. A swipe crossing two pixels cancels the delayed press.
PID 32010 selected the title action using a swipe and a distant tap.
Controlled steps and cover and touch traces are in [the input run](../execution/TRACKER.md#relative-input-and-foreground-display).
Desktop PID 2167 used absolute pointing through normal shutdown.

### A42 · Android screen timeout during play · Medium · PASSED

Run an imported machine without further input on the tablet. Expected a
visible session to keep presenting. Android could time out after two
minutes even when the guest is busy. The NativeActivity had no request
to keep the screen on. The game may already suppress idle behavior
inside Windows. The test only measured Android's timeout. Use a foreground Android window flag. Verify
the two-minute timeout in foreground and release upon backgrounding.
The tablet's foreground window held the display for 133 seconds past
launch and 125 seconds after the last physical input. The system timeout
remained 120 seconds. Home released the request. A hot resume in the same
PID reacquired it. No Windows policy change. See [the idle test](../execution/TRACKER.md#relative-input-and-foreground-display).

### A43 · Android arrow over an exclusive game · Medium · PASSED

Move the keyboard cover pointer in StarLancer on the S9. Expected only
the game pointer, with movement confined to the guest window. Android
showed its arrow and stopped absolute motion at the display bounds. The
adapter used display coordinates without asking for pointer capture.
Request capture for focused exclusive DirectInput sessions. Android 16
provided contact coordinates for the pad, so re-anchor every stroke.
The S9 reported a capture owner in StarLancer, none at Home or on the
Windows desktop, and the same owner after resume. The host edge regression
passed. See [capture evidence](../execution/TRACKER.md#exclusive-game-pointer-capture).

### A44 · Cover rotates exclusive motion · High · PASSED

The owner moved right in the StarLancer menu on S9 PID 10207 and saw down.
Moving up went right. Expect right and up respectively. Android reports
portrait pad ranges on the landscape cover. The adapter assumed the
reported device axes align with the screen. Read the device's pad ranges.
Map vertical travel to X and negative horizontal travel to Y for portrait
sensors in landscape. The signed regression passed. The S9 identified its
cover and the owner could move up by swiping up. See the [axis test](../execution/TRACKER.md#captured-touchpad-orientation).

### A45 · Short travel on the captured cover · Medium · PASSED

Swipe the full height of the S9 cover from the bottom of the StarLancer
menu. Expect to reach the top. The owner reached roughly the middle.
The captured sensor reports shorter distances than the host view. Apply
2× travel to captured pad deltas. Real cover motion in PID 12628 reached
479 guest pixels on a 480-line screen. Verified fractional movement and
button edges in [A45 verification](../execution/TRACKER.md#captured-touchpad-gain).

### A46 · Uneven desktop text on the S9 · Medium · PASSED

Open Control Panel, Gaming Options, Add Game Controller on the 1024x768
desktop. The controller list has uneven strokes. A one-pixel stem should
have the same apparent weight at every position. Paint replicates the
top-left pixel at a fractional 77/32 enlargement. Alternating widths of
two and three pixels appeared even in a single word. Weight neighboring
cells only at output pixels spanning an edge. A signed debug build passed
the native line-weight regression, API 36 emulator and S9 controller list
comparison. See [the screen evidence](../execution/TRACKER.md#desktop-text-scaling).

### A47 · System bars intercept the Windows edges · High · PASSED

On the landscape S9 open the desktop and tap Start or a title bar at the
very edge. Windows should get the click. Android owns the input under its
status bar and taskbar. dumpsys window shows y=0..52 and 1764..1847 over
the native window. Edge-to-edge layout draws behind the system controls.
The activity did not request immersive mode. Hide system bars on focus
gain with transient swipe reveal. Guest button edges arrived at rows 0
and 767 on the S9. Start and Close worked. Home restored both bars and
resume hid them. See [A47](../execution/TRACKER.md#immersive-guest-window).

### A48 · AVD bottom taps after resume under display override · Medium · IN PROGRESS

Use the API 36 AVD, override wm size to 1848x2960 and lock rotation 1.
Launch desktop, open Start, press Home, return and tap Start at 323,1817.
Expected the menu. In PID 2176 the desktop accepted icon selection while
the menu stayed closed. Check input transformation and the Android taskbar.
The emulator reported a 1080x2400 physical input frame and 2960x1848
logical picture. Its selector had measurement disabled. Restoring size
and rotation recreated the activity. Start and shutdown succeeded. See
[A47 evidence](../execution/TRACKER.md#immersive-guest-window).
With the same dimensions and measurement enabled on PID 2135, Start opened
immediately after Home and resume. With a preceding edge swipe the menu
sometimes stayed closed even though both button edges arrived at 30,755.
The guest also received a desktop drag from the swipe. Opening and closing
My Computer restored Start. Investigate guest shell state after a drag.
Android delivered the expected coordinates in both cases.

### A49 · Installation hidden from file managers · High · PASSED

The existing Android debug path requires run-as and a host import script.
An owner should be able to supply a closed Mac ZIP and maintain the live C
drive with an Android file manager. The native port hardcodes files/machine.
Test shared Documents access, a clean launch, recovery and an in-place
upgrade with the Mac snapshot on the isolated API 36 emulator.

The setup shell uses a user-approved storage grant, built-in ZIP browser
and a verified temporary folder. Both emulator and tablet booted from the
shared folder. The clean S9 install entered the ZIP browser after the owner
granted access. Samsung My Files opened the live C drive. No private copy
option in the published setup. See [the ZIP test](../execution/TRACKER.md#mac-zip-import-and-shared-storage).

### A50 · Shared storage lacks flock · High · PASSED

The API 36 emulator extracted a Mac machine into Documents but PID 2190
failed before mounting. Expect an exclusive drive and a booting session.
C.host-lock was zero bytes and flock -xn on its descriptor returned
Function not implemented. Android's FUSE volume lacks advisory locks.
Use a private per-profile lock base for the user's shared machine and
verify the native registry and file backend against the shared folder.
AVD PID 2730 owned the private lock while Explorer ran from Documents.
Notepad wrote a file in C/My Documents and the journal changed on exit.
PID 3171 booted again. Both shut down with status 0. See the [storage
run](../execution/TRACKER.md#mac-zip-import-and-shared-storage).

### A51 · Safe mode persisted across Android restarts · High · PASSED

On API 36 PID 2500 choose Machine → Restart in safe mode, dismiss the
warning, then restart normally. Expected a normal Windows desktop. Observed
the Safe Mode warning and corner labels again (menu/safe1.png, normal2.png).
Activity recreation reuses USER's process-static safe_mode_start. The session
only set it on a safe boot. See the cold-boot verification below.

### A52 · Remapped provider retained after activity restart · High · PASSED

On the API 36 AVD map a shared folder to D and restart Windows via Machine.
PID 3152 crashed in Files::Store::Flush during Media::Swap on the next boot.
Expected a boot with the remembered drive. menu/restart-crash.log frame 1
identifies a stale provider. The process-wide Files::System caches pointers
past the session lifetime. A new process also avoids reusing the state of
an interrupted Windows security dialog or game. Test a real cold restart,
normal after Safe Mode and startup after ordinary Shutdown. PID 7346
reopened the desktop after PID 6978 exited with status 0.

A51 and A52 **PASSED** Cold-boot relay in :restart waits for the old
process to exit after the native worker releases its lock. With
a remembered read-only test folder on D, 4815 → 4940 entered safe mode
and 4940 → 5080 entered normal Explorer. See the PID logs, safe3.png,
drives2.png, dfile3.png. Keeping the session globals confined to one boot
also avoids changing safe-mode behavior for the other hosts.
### A53 · Three-finger menu tap drops staggered contacts · High · PASSED

The tablet owner got the menu only once per four to six attempts. Tap
with three fingers and vary both the time between contacts and the time
before lifting. Expected one menu and no click. Guest::Gesture required
three contacts in 100 ms and the last lift by 450 ms. The latter also
compared pointer index zero with the first contact after other fingers
become index zero. Check staggered placement, held touches, release order,
guest button events and ordinary taps on the dedicated Android 16 AVD.
On the first fix, emulator PID 2447 opened Machine in 11/11 injected
trials. Waiting 125 or 200 ms before placing finger two also sent a desktop
button pair. TickButton committed a stationary desktop hold at 100 ms.
Verify the same trace after extending only the stationary desktop threshold,
including normal clicks, a double tap and a two-finger touch.
**PASSED** Open on the third simultaneous touchscreen finger, release
pending guest input on finger two and consume the rest of the gesture.
The desktop commits a stationary single finger after 300 ms. Lifting or
dragging still acts immediately. Retain the game's 150 ms steering delay.
API 36 PID 3307 recorded 11 opens and no guest button transitions during
those chords, including a 404 ms roll and a two-second hold. Single and
double taps produced three click pairs. Tab PID 24433 showed Machine before
lift with a staggered injected tap. The owner confirmed improved physical tap recognition on the S9.
### A54 · Secondary clicks missing · High · PASSED

The S9 owner reports no right click with a cover tap or corner press,
touchscreen pair or Bluetooth mouse. On the stock API 36 AVD inject a
mouse DOWN, BUTTON_PRESS, BUTTON_RELEASE, UP sequence with SECONDARY
over blank Windows desktop space. Expected a context menu. PID 2146
logged button=1 then 0, and a button-only pair and two touchscreen
fingers produced no buttons. See button-before.png and 2146.log.
Guest::Button and Motion pass only bit 0 to USER. Absolute input filters
button events, captured input masks out secondary and Gesture discards
all two-contact taps. Check press, movement, release and control cases.
**PASSED** Store the complete primary/secondary mask through the press
delay, motion, capture and release. Coalesce Android's duplicated button
edges. Wait until both fingers lift before committing a secondary tap.
A third finger cancels the tap. API 36 emulator PID 3072 and S9 PID 28565
both displayed Explorer context menus with injected events. See the
[button traces](../execution/TRACKER.md#secondary-clicks). Physical
cover and Bluetooth verification is still open.
### A55 · Guest Wi-Fi tray click exits Android · High · PASSED

API 36 debug desktop, grant storage, enable Wi-Fi in Windows, deny
precise location, let Explorer start the tray utility. Tap the wireless
icon. Expected the Windows list and permission guidance. PID 2178 and
cold PID 2469 both died after mouse up. Android exit-info lists signal
11 with no tombstone. Last guest log only shows the click. Separate the
guest action from Java callbacks and isolate the failing host path.
Evidence under build/android/menu/{2178,2469}.log, wifi-tray-denied.png.
**PASSED** The device action called Java from inside the translated
DeviceIoControl path. Deferred the handoff using an atomic action ID
that the native worker drains after app.Pump returns. No guest buffers or
passwords cross the boundary. PID 2589 opened the list, refreshed and
invoked the Android system panel. PID 4130 repeated the tray open, three
manual scans, system panel, disable, re-enable and reopen, then exited
normally. See [Network checks](../execution/TRACKER.md#android-network-menu).

### A56 · Stale network list after re-enabling Wi-Fi · Medium · PASSED

Open the guest list without location access. Disable the guest adapter,
enable it again, grant foreground location and return to the same window.
Expected the current access point. PID 2589 displayed connected status
with an empty list until Refresh, see wifi-results.png and wifi-refreshed.png.
Disabling reset generation to zero. Explorer reused the old generation
number and skipped the first list update. Advance the counter on removal
and publication. API 36 PID 4130 removed the icon, re-enabled it and showed
the active SSID on the first open. See no-tray-final.png and wifi-toggle-list.png.
test_android_network covers the generation transition and late scan delivery.
### A57 · Guest listener probe lost its test data · Low · PASSED

Start the LISTEN fixture and pipe ping into adb exec-out from the host.
Expected four echo bytes. PID 3164 received an empty stream, LISTEN FAIL.
The harness incorrectly sent the payload via exec-out stdin. Sent it in
a pipeline inside the emulator. PID 3261 echoed TCP and UDP over the LAN
interface and PID 3700 echoed both on loopback. See the [LAN
run](../execution/TRACKER.md#android-network-menu).

### A58 · Flight Stick enumerates as a rudder · High · PASSED

Enable Flight Stick and enumerate attached DirectInput 7 joysticks. Expect
one stick with a throttle and a rudder axis. The AVD Windows installation
reported 1284 (0x504, standalone rudder), despite WinMM reading all six
axes, twelve buttons and an eight-way hat. A game filtering by subtype
could miss it. The initial mapping set JOY_US_HASRUDDER. Evidence in build/android/menu/2968.log.

A second AVD run, PID 3081, reported 516 (0x204 traditional)
when the usage flag was removed. Set JOY_HWS_ISYOKE in the hardware flags
and keep the default usage bits. PID 3318 returned 772 (0x304 flight
stick), six axes and twelve buttons. PID 3437 repeated that result after a
restart with a virtual Xbox device. Gamepad uses JOY_HWS_ISGAMEPAD.

### A59 · Test input can display stuck controls after disconnect · Medium · PASSED

Enter Gamepad → Test input, hold a trigger and unplug the controller.
Expected the connection and neutral values to update immediately. The
readout still showed LT 51657, RT 57054 and POV 315° after the virtual
controller was removed (pad-unplug.png). Exiting the panel published
neutral values. Device events cleared the state but skipped the test
view refresh. Refresh it on removal and release the preview state.

PID 3768 now shows Waiting, both triggers at zero, no lit buttons and
centered POV while disconnected (pad-unplug2.png). The test view runs a
separate throttle. WinMM resumed at idle and a held axis and Y injected
after closing reached mask 3080. Disconnect released it to mask 0, centered
X/Y/R, LT/RT zero and POV 65535 with Z held at 18442. Reconnection to the
same descriptor selected the controller automatically (pad-reconnect2.png).

### A60 · Windows Game Controllers draws only X/Y · Medium · FAILED

Enable Flight Stick and run control.exe joy.cpl in the AVD desktop. Open
Properties → Test. Expect axes, hat and buttons. AVD PID 3908 shows one
controller with status OK. X/Y responds. During A+B, upper-right POV and
analog triggers the hat and button boxes are blank (pad-control.png,
pad-control-test.png, pad-cpl-live.png). WinMM reports all controls.
The panel layout or its control creation may account for the difference.

Reproduced with Gamepad on the same desktop (pad-cpl-gaming.png).
The cause of the incomplete property page remains open. DirectInput 7
GetCapabilities and EnumObjects reported six axes, ten buttons and a hat.
Acquiring in a guest window and polling returned X/Y/Z/R/U/V of
13312/54244/62739/19957/43690/57054, POV 4500 and A+B, then neutral
(PID 6423). Flight Stick PID 6888 returned 6/12/1 and A+B+LT+RT. The
in-game controls were usable. Investigate the controls created by the
Windows property sheet and their painting. Recheck both profiles before
closing. Android Test input provides a live view of all mapped controls.

### A61 · Joystick regression test used the old direction argument · Low · PASSED

After switching the mapper to horizontal and vertical values, compile
tools/TestAndroidGamepad.java. Expected every call to use the new signature.
One trigger hysteresis test still passed the old POV value 0. javac rejected
the missing argument. Pass X=0 and Y=−1 for North. Java compilation and
execution with assertions enabled passed, including all eight directions
in both button layouts, release, simultaneous controls and profile changes.

### A62 · Layout test checked the preceding process · Low · PASSED

Run the 16 → 14 or 14 → Gamepad layout check. The guest probe enumerates
once. Expect the new caps and live input in a new process. A harness
omission sent events after exit and read the earlier PID (7407 and 7758).
Cold-launch the probe first and bind the log assertions to the new PID.
PID 7667 reported 6/14/0 with mask 3073. PID 7958 reported 6/10/1, mask
1 and POV 4500. See the Flight Stick D-pad entry in the tracker.

### A63 · API 36 standalone setup probe crashes after the first boot · High · PASSED

Build platform/android/setup-probe/build.sh and launch BootProbe on the
ARM64 API 36 AVD. Expect two serial markers and disk verification. PID
22843 threw NoSuchMethodError at BootProbe.java:132 reading COM1. This
blocked the standalone QEMU check. The installer itself uses readAllBytes.

The host JDK exposed Files.readString through --release 17. Compile
against android.jar and the build tools lambda stubs instead. The Android
API surface rejects both old calls at build time. Read the small files as
UTF-8 with readAllBytes. On emulator-5580 PIDs 23027 and 23078 both passed
floppy, CD and IDE readback. See boot-api36.log, fixed1.log and fixed2.log
under build/android/perf/merge3448341/.

### A64 · Isolated installer points users to the regular machine · Medium · PASSED

Import a Mac ZIP in the isolated test build and open Machine → Drive D.
Expected Documents/Neo98-ISO-Test/D. The menu showed Documents/Neo98/D
even though machine.path selected the isolated directory. Hardcoded paths
in the menu and import errors could direct troubleshooting to the wrong
installation. No incorrect mount was observed.

MachinePanel uses the configured folder. MacMachine names the actual
destination on refusal and describes D relative to the machine. The new
MacMachineTest refusal case passed. Compare drive.xml and drivefixed.xml
in build/android/perf/merge3448341/. After an in-place APK update PID
23429 showed the correct path before and after visiting Video.

### A65 · Test project cannot resolve AAPT2 · Low · PASSED

First standalone panel assembleDebug failed at processDebugResources
instead of producing the fixture. The isolated settings file configured
only plugin repositories. Added dependency repositories as in the main
Android build. Rebuilt offline successfully. See
build/android/synthetic/panel-repositories.log and panel.log.

### A66 · Android instrumentation class not found · Medium · PASSED

Installing the first panel APK and running am instrument with the full
class name returned INSTRUMENTATION_FAILED. The manifest's relative
class resolved under the paneltest application ID instead of the Java
namespace, confirmed by pm list instrumentation. Use the fully qualified
name. The [smoke command](../execution/SMOKE.md#synthetic-menu-test) passed repeatedly. Compare
build/android/synthetic/instrument-missing.log and
build/android/panel-test/results/panel.log.

### A67 · Synthetic capture shows unchecked defaults · Low · PASSED

Render the dialog immediately after switching to System. The image
showed empty checkboxes for enabled choices during the initial drawable
animation. The test now compares checkbox state to launch choices and
finishes drawable transitions before capture. The repeated test passed
and System.png showed the saved states. Production animations unchanged.

### A68 · Ambiguous controller focus and page direction · Medium · PASSED

On ae273c6, open Machine → Operations on the S9. Use D-pad up/down
until Drives receives focus. Operations stays visible, both headings
turn navy and left/right changes the main tab. This obscures which
command A will select. Expected a single highlighted control, horizontal
page changes and vertical command selection. MachinePanel added the
page strip to the command list and used the same fill for selection
and focus. Local evidence in build/android/perf/state25/nav-review/
includes current.png and focus.xml. MachinePanel now keeps both strips
outside the row list and gives the active page a navy underline. The
[synthetic tests](../execution/SMOKE.md#synthetic-menu-test) passed
three consecutive runs with one navy focus, immediate page changes,
focus restoration and disabled controls skipped.

### A69 · Initial menu focus on the close icon · Medium · PASSED

Open the new panel and check focus after the first layout without
tapping Operations. Android automatically focused × instead of the
first command. A could require a second press. The original screenshots
had reselected Operations before capture. The title and footer close
buttons now accept clicks outside the focus list and the newly attached
dialog requests the first row if necessary. See nav-review/initial-focus.log
under build/android/perf/state25 and the first-open assertion and
Operations.png in the three passing runs.

### A70 · Synthetic HAT repeat interrupted by focus transfer · Low · PASSED

Inject HAT down immediately after showing the dialog and waiting for
the main queue to idle. The first step worked but the hold stopped
before the expected second step. The activity releases gamepad input
when it loses window focus, which can occur after queue idle. See
build/android/perf/state25/nav-review/early-hat.log. The fixture waits
for the dialog to gain window focus before injecting and checks both
repeat and stopping on neutral. Three consecutive runs passed with
the production release behavior intact.
