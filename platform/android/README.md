# Native Android build

Run `python3 -Bu platform/android/synthetic.py` for the
[synthetic CI suite](../../android-build-docs/performance/experiments/EXP-042.md).
It uses generated data and runs without a Windows installation, a game,
a specific device or a save state. The macOS runner tests FEX and ARM64
vector paths. Linux exercises offscreen Vulkan with Mesa. Both run the
Java and native System checks. The commands below for private machines
are for interactive use and diagnosis.

The optional [machine state experiment](../../android-build-docs/performance/PROFILING.md#exp-024)
requires a separate Debug build and private writable layers. Its
**Save states** tab has ten numbered
slots with local timestamps. Existing quick saves appear newest first.
Use **Save N** in an empty row, or confirm replacement in an occupied
row. **Load N** backs up the session and restarts into that snapshot.
Loading restores memory, private drives and registry, including game
settings at capture time. Removing app data destroys private snapshots.
Ordinary APKs use the standard installation and hide this tab.

In the private build, **Machine → Drives** mounts a folder on D: and an
image or folder on CD-ROM E:. External mounts last for the session.
Writes to a read/write folder are real and cannot be undone by loading
a snapshot. Use **Return to Internal D:** and **Eject CD-ROM** before
saving or loading. This reattaches the private D: layer. Ordinary builds
retain their saved mount preferences.

Use JDK 17 and Gradle 8.11.1 on Apple Silicon or Linux x86-64.
Gradle also builds the [ISO installer](installer/README.md) with Python 3.13+,
bsdtar and the host LLVM tools.
Set ANDROID_HOME to the SDK root and put platform-tools on PATH.
Install glslangValidator on PATH (Homebrew glslang or Linux glslang-tools).
Run from the checkout root. Install the SDK packages once.

```sh
sdkmanager 'platforms;android-36' 'build-tools;36.0.0' 'ndk;29.0.14206865' 'cmake;3.31.6' platform-tools
python3 platform/android/dependencies.py
export GRADLE_USER_HOME="$PWD/build/android/gradle-home"
gradle -p platform/android --project-cache-dir "$PWD/build/android/cache" clean assembleDebug
```

The debug APK in build/android/app/outputs/apk/debug targets Android 16
and contains the arm64-v8a runtime and DOSBox Pure core. Start a dedicated API 36 ARM64 AVD
and set ANDROID_SERIAL to its adb serial. With Pillow installed, run

```sh
python3 platform/android/smoke.py
```

The test replaces the debug app, cold starts it, checks the two color
bars, presses Home, waits for native window teardown, and checks both
colors after resume in the same process. See build/android/lifecycle.log,
first.png and second.png under build/android. The fixture uses the shared Direct3D Vulkan
backend. It checks all 128 × 128 pixels after fixed-function and translated
pixel shader draws, then presents via an Android swapchain. The test samples
the displayed result twice, including after native window recreation.

The FEX cross-build uses Python 3.10+, patch and the SDK Ninja. Re-run
dependencies.py after changing FEX patches or pins. It prepares sources and static
libraries in build/android/fex. Both NDK and Gradle select native API 35,
the highest level in the pinned sysroot. The APK requires API 36.

The debug activity runs the patched FEX backend on creation. The test
requires block addresses, the result of x86 call/return and conditional
branching, a second result after code invalidation, a rejected guest store
and a successful retry after changing page rights. It also checks the
CPU brand and topology via translated CPUID instructions. The Android
backend registers one MIDR. Use guest APIC ID zero on every physical core
so that FEX can look up that MIDR even after a worker migration. See lifecycle.log.

## Install from a Windows 98 SE ISO

For a build with on-device setup, follow the [installer build instructions](installer/README.md).
The ISO and ZIP choices appear on first launch after granting storage access.
Use the separate ISO test package when another machine already exists.

1. Copy your full Windows 98 Second Edition ISO to **Download** or a subfolder.
   Keep the product key handy. Allow at least 3 GiB plus the size of the CD
   image in free internal storage.
2. Select **Install from ISO**, browse to the image and confirm the filename
   and destination. Enter your own 25-character key. Review the license
   agreement before confirming unattended installation.
3. Allow time for file copying, reboots, hardware detection and conversion.
   Installation can take over an hour. Plug in the device and give it room
   to dissipate heat. The progress display reports milestones after each
   page closes. The Windows 98 picture appears below progress in portrait
   and to its right in landscape. The preview pauses during registration.
   Use **Cancel installation** to discard this attempt.
4. The finished machine opens at the desktop. Later launches check the
   registry journal, drive index and required Windows files before starting.
   Keep the CD image as your backup. The app copies the Windows cabinet
   files to drive C during setup.

To replace a machine, close Windows and move the entire existing machine
folder somewhere safe. The assistant refuses to merge two installations.

## Install from a Mac ZIP

Select **Import a Mac ZIP** to copy a closed installation, including its registry, programs and saves.

1. Choose Start, Shut Down in Windows on the Mac. Wait for Neo98 to exit.
2. In Finder press Command-Shift-G, enter `~/Neo98` and go up one level.
   Control-click the Neo98 folder and choose Compress. Compressing the
   folder in one operation includes the hidden drive indexes. A ZIP of
   just C omits the matching registry.
3. Transfer the resulting ZIP to **Internal storage → Download** on your
   Android phone, tablet or emulator. Keep enough free space for both the
   ZIP and the expanded machine, with room for saves.
4. Open Neo98 and choose **Open storage settings**. Enable **Allow access
   to manage all files** for Neo98 and press Back. Android grants broad
   access to shared storage, including files outside the installation.
   The native drive needs regular files it can rename and update in place.
5. The built-in browser starts in Download. Choose a ZIP, verify its name
   and destination, then select **Import and start Windows**. Wait for
   the desktop. Later launches open Windows directly.

### Find the live drive

Open My Files, Files or your preferred file manager. Select
**Internal storage → Documents → Neo98**. The app uses that installation
in place on primary shared storage. On Android's main profile the usual
path is `/storage/emulated/0/Documents/Neo98/`.

| File or directory | Purpose |
| --- | --- |
| `C/` | Live Windows drive, including programs and saves |
| `C/My Documents/` | Documents saved inside Windows |
| `D/` | Internal D drive, imported when supplied or created on first use |
| `C.registry` | Matching guest registry change journal |

Close Windows before editing, moving or backing up these files. Back up
the entire folder with hidden files enabled. Other apps with broad storage
access can see and edit it. Use only a trusted archive. Keep the ZIP
private. To replace the installation, move the whole old folder to a
safe location first. The importer refuses to merge with an existing
folder. When a complete folder is present after reinstall, confirm its
use on the setup screen. Storage permission may need to be granted again.

### Machine menu

Touch Windows with **three fingers**. The menu opens when the third
finger touches the screen. Lift at your own pace. Android Back and **Ctrl+Alt+M** also open
the menu. Clear the shortcut checkbox to give that combination to Windows.
The menu opens on Machine → Operations. Tap any tab or page to open it.
Dark blue marks the active main tab. A lighter blue marks its active
page. The dotted white border shows which control A or Enter will activate.

| Action | Controller | Keyboard |
|---|---|---|
| Previous or next main tab | LB or RB | Ctrl+Shift+Tab or Ctrl+Tab |
| Previous or next page | D-pad left or right | Left or right |
| Move between controls | D-pad up or down | Up or down |
| Select, toggle or apply | A | Enter or Space |
| Cancel an edit, go back or close | B | Esc |

Tabs and pages wrap. Returning to a page restores the focused control
while the menu stays open. Hold up or down to scroll through enabled
controls. Movement stops at either end. Restart and overwrite prompts
start on Cancel and keep navigation inside the prompt.

On Save states, left/right switches between Save and Load for the same
slot. Up/down stays in that column and skips unavailable loads.

| Tab | Pages and controls |
|---|---|
| Machine | **Operations** has restart, safe mode, crash reports, pause, pause on focus loss and shutdown. **Input** has the shortcut, mouse release and guest key commands. **Drives** has CD-ROM E: and folder D:. **View** shows Coming soon. |
| Gaming | **Gamepad** opens the controller settings. **DOS** shows Coming soon. |
| Network | Internet, LAN and Wi-Fi |
| System | **Video** and **CPU** |
| Save states | Ten slots in the private save-state build only |

Choose **System → Video → Use 1280 × 1024** for a larger Windows desktop. Close
the menu to keep working and restart later, or select **Restart Windows to apply…**
and confirm after saving your work. Clear the checkbox and restart to
return to the resolution saved in Windows. See [desktop resolution](#desktop-resolution).

Open **System → Video → Show FPS counter** to turn the frame-rate display on or
off. Close the menu to resume Windows. The app remembers your choice.
See [how FPS and DX are measured](#on-screen-fps-counter).

**System → Video → Persistent Vulkan pipeline cache** is on by default. It reuses
driver data between launches to reduce stutter when a scene first appears.
Changing this option takes effect on the next Windows start or save-state
load. When off, Neo98 skips both reading and writing the cache file. The
existing file stays in Android's private app cache and can be reused when
you turn the option back on. Android may reclaim that space. The setting
leaves the Windows drives and in-session graphics behavior unchanged.

**System** has two pages. Select **Video** for display and rendering
or **CPU** for FEX and idle scheduling. Scroll for additional choices.
Except for the live FPS counter, changes apply at the next Windows
start or state load. The restart button appears when either page has
pending changes. Save your work before confirming. Save states restore
their own guest display mode. Restart at the desktop to test a change
to the Windows resolution.

The performance options below start enabled except for shorter FEX
blocks. The app preserves your previous FPS, resolution and pipeline
cache choices. To compare behavior, change one option at a time.

| System → Video | What the option does |
|---|---|
| Batch compatible draws | Combines compatible fixed-function draws. Turning it off disables strip joining and fan grouping while retaining their saved choices. |
| Join triangle strips | Joins compatible solid quads. |
| Group non-overlapping triangle fans | Groups passes only when their projected regions are safely separated. Requires batching. |
| Keep fan groups across texture changes | Changes textures inside an existing group. Requires fan grouping. |
| Skip redundant Vulkan bindings | Reuses unchanged graphics state. |
| Reuse descriptor lookup storage | Reuses the memory for looking up textures and shader inputs. |
| Copy only referenced vertices | Reduces the vertex data copied from Windows per draw. |
| Skip surface uploads before full clears | Avoids copying color data that the next clear will overwrite. |
| Accelerate 16-bit color conversion | Uses ARM64 vector instructions for eligible RGB555 surfaces. |
| Retain full color during conversion | Saves both color representations in the conversion pass. Turning it off uses separate copies with the same precision. |
| Accelerate game scaling | Uses ARM64 vector instructions for eligible fullscreen enlargement. |
| Align display updates with DirectDraw | Adjusts polling around exclusive frame updates. |

| System → CPU | What the option does |
|---|---|
| Share FEX block exits | Shares code for returning to Neo98 at the end of a time slice. Both modes check the same execution budget. |
| Use shorter FEX blocks | Experimental, off by default. Limits translations to 64 guest instructions per block instead of 300. Can reduce compilation cost and slow some programs. |
| Limit idle sleep to guest deadlines | Wakes a quiet guest for upcoming work instead of always waiting 2 ms. |

Windows and audio pause while the panel is visible. Pause leaves a small
**Paused · Tap to resume** button. Reopen Machine to see Resume. The focus
checkbox controls pausing when a visible guest loses focus. Home and lock
pause the guest. The app remembers both checkboxes.

* **Restart** and **Restart in safe mode** require confirmation. Save your
  work first. Each starts a new desktop session. Safe mode applies once.
  **Shut down Windows** opens the guest dialog. Confirm the choice inside
  Windows.
* Use **Send Alt+F4** to close the active Windows program and **Send
  Ctrl+Alt+Delete** for Close Program. **Release mouse** is available while
  a game owns the pointer. The first click inside the game recaptures it.
* **Write crash report** saves the current guest screenshot, JSON and
  Markdown locally in Documents/Neo98/Reports. The panel displays the path.

**D:** defaults to Documents/Neo98/D. Choose a folder on internal storage
or an accessible removable volume. Windows can write to it unless you
check **Read-only** in the browser. **Return to Internal D:** brings back
the original folder. Changes to a writable volume affect the selected
files directly. Close files and DOS programs before switching drives.

**E:** is the read-only CD-ROM. Select a folder, ISO or CUE sheet with
its accompanying data files. **Eject** leaves the drive empty. Restart
restores the selected paths. When media is missing the app uses Internal D:
or leaves E: empty, shows the missing location and lets you locate it or
clear the selection.

### Check a ZIP before publishing

The importer accepts C and C.registry at the archive root or inside
an enclosing path. A sibling D folder is optional. Imports preserve
its contents. Launching an older installation creates an empty D only if
the folder is missing. Keep hidden index files. It ignores Finder metadata,
limits the archive to 200000 entries, checks free space with 128 MiB
reserved, and verifies expanded lengths and CRCs. It checks the registry
signature and version, drive index, EXPLORER.EXE, SYSTEM.DAT and USER.DAT.
It cannot verify authorship, a complete guest boot or matching journal
history from the archive alone. Import only trusted snapshots.

Run the standalone synthetic tests from the checkout root with JDK 17.

```sh
work=$(mktemp -d)
javac -encoding UTF-8 -d "$work" platform/android/src/main/java/org/neo98/android/MacMachine.java tools/MacMachineTest.java
java -cp "$work" org.neo98.android.MacMachineTest "$work"
```

### Synthetic menu test

The [API 36 panel fixture](../../android-build-docs/execution/SMOKE.md#synthetic-menu-test)
runs the actual Android menu and checks the native command queue in an
isolated test package. The app requires no guest files or permissions.

### Developer tools

The launcher keeps a small path file and startup selector in app storage.
Neither contains the public C drive. `files/launch` contains `desktop` for
normal launch, or a full guest executable path for direct launch. The
debug-only native entry point also supports the original isolated emulator
fixture at `files/machine` when `files/machine.path` is absent. Removing
the selector is reserved for debug probes. Do not mix the two installation
workflows on a test device. Private debug fixtures disappear with app data.

### Import on the dedicated emulator

The staging and launch scripts target the dedicated emulator. Use an idle
debug installation with enough private storage for the writable copy.
Set ANDROID_SERIAL and run the test above once. Close the desktop machine
normally so the drive and registry represent the same session.

```sh
adb shell am force-stop org.neo98.android
python3 -B platform/android/stage_machine.py
python3 -B platform/android/launch.py 'C:\WINDOWS\NOTEPAD.EXE'
```

Wait for the guest to exit and the journal to flush before stopping the
debug process for the next run. Check the guest status in Logcat. Start
a new process for each mode.

```sh
adb logcat -d -s Neo98:I
adb shell am force-stop org.neo98.android
python3 -B platform/android/launch.py desktop
```

The debug staging tool holds the existing machine lock through the snapshot.
It streams an anonymous local archive into a fresh private directory and
checks the journal digest before publishing the machine. It refuses to
replace an existing import. An in-place update with `adb install -r` and
the same signing key preserves the copy. Clearing app storage or uninstalling
deletes that private debug drive and journal. Keep the emulator and its backups
private. Use `python3 -B platform/android/launch.py probes` to return to the native tests.

## Gamepad menu

Pair the Xbox controller in Android. Press a button to choose the first
controller, or open **Gaming → Gamepad → Select controller…** to pick another one.
Neo98 remembers that device across reconnects. **Test input…** works before
Windows sees a controller. Move each stick, press both triggers and check
the D-pad and button indicators. B returns to settings. Testing uses a
separate throttle so you can try the full range during a paused flight.

Check **Show controller in Windows** to expose one controller in slot 1.
New installations start with this off. The slot stays present while the
controller sleeps. Disconnecting releases the buttons, centers the sticks
and clears the hat. Pairing and reconnecting use Android's input system.
Use **Start → Run → control.exe joy.cpl** in Windows to verify status OK.
Click **Refresh** after switching profiles. Reopen games that enumerate
controllers once at startup. The Windows Test page only drew X/Y in our
Windows 98 installation. Use **Gaming → Gamepad → Test input…** for all controls.

| Windows control | Gamepad | Flight Stick |
| --- | --- | --- |
| X / Y | Left stick | Left stick, roll / pitch |
| Z | Right stick horizontal | Throttle, right stick up increases it |
| R | Right stick vertical | Rudder, right stick horizontal |
| U / V | LT / RT | LT / RT |
| Hat | Eight-way D-pad | Eight-way D-pad or four extra buttons |
| 1–4, 5–6 | A, B, X, Y, LB, RB | Same |
| 7–8, 9–10 | View, Menu, left and right stick clicks | Same |
| 11–12 | Optional LT and RT, off by default | Optional LT and RT, on by default |

For a joystick game that only takes buttons, switch to **Flight Stick**
and check **Use D-pad as buttons**. Windows then reports zero POV hats.
With LT and RT as buttons, Up, Right, Down and Left are **13, 14, 15, 16**.
Clear the trigger checkbox and they become **11, 12, 13, 14**. The D-pad
label updates to match. Diagonals press two buttons together. **Test input…**
shows the numbers. The setting is saved for Flight Stick and starts off.
Gamepad always uses its eight-way hat. Menu navigation works in both layouts.

The profile button switches immediately for the whole machine. Throttle
starts at idle each boot. Full deflection takes two seconds from idle to
full. Release the stick to hold speed. Opening the panel, changing profiles
or reconnecting preserves the throttle. Left and right radial dead zones
start at 12%. The trigger buttons press at 50% and release ten percentage
points lower. The sliders adjust these values. The analog axes remain
available with trigger buttons enabled.

Hold **View + Menu** together for half a second to open the panel, even
with the Windows device disabled. See [menu navigation](#machine-menu).
To edit a slider, press A. Arrows appear around the percentage. Adjust
with left/right, then press A to apply or B to cancel. Dragging a slider
with touch or the mouse changes the setting immediately. Android reserves
the Xbox and Share buttons.

## Network menu

Open the overlay with three fingers or Back, then choose **Network**.
Each switch is saved on the Android device and takes effect during the
session. Device Manager shows the same virtual Ethernet adapter as on
the Mac. The address at the bottom of the tab is the host IPv4 address
the Windows adapter uses.

* **Internet connected** defaults to on. Windows uses Android's network
  connection through the shared Winsock provider. Clear this to pull the
  virtual cable. The guest keeps its card and local sockets. This is the
  same cable simulation as on Mac. Network access also works over wired
  Ethernet or a mobile connection.
* **Allow LAN connections** defaults to off. Windows programs listening
  on a wildcard IPv4 address bind to loopback by default. Turn it on before
  starting a server to bind those ports on all interfaces. Restart any
  server that already opened a port. Use the adapter address on the LAN.
* **Wi-Fi in Windows** defaults to off. Enable to show Android's visible
  networks, the current connection and signal strength in the Windows
  taskbar. Open the wireless icon by the clock and choose **Refresh
  Network List**. Android requires precise location permission and the
  device Location switch for Wi-Fi scans. Select **While using the app**
  or **Only this time**. The system throttles scans and may return cached
  results. Turning the option off removes the icon and the list. Internet
  and LAN work independently of scan access.

Use **Android Wi-Fi settings** in Network to select an access point and
enter its password on the device. Windows radio and connection requests
open the system panel for user confirmation. Avoid entering keys in older
Windows tray utilities that show their own prompt. Android manages the
device connection and credentials. Neo98 passes the network names,
connection flags, signal, link speed and Wi-Fi IPv4 address to the guest
while enabled. It keeps the scan list in memory.

The tray uses the existing Mac installation's Windows hardware manager at
`C:\WINDOWS\NEO98HW.EXE`. Enable the option in a Windows desktop session.
The icon appears once Explorer starts. If the file is absent, update the
installation on the Mac and transfer a fresh, closed backup. Standalone
guest programs can still use Winsock without Explorer.

## Installed guest acceptance on the Mac emulator

Stage 4 ran against one closed-machine snapshot with the registry journal.
The direct process opened Notepad through FEX. It saved the two-line text
under My Documents. The Explorer process opened that file through its
association in Notepad, including the saved Word Wrap setting. Use the
guest's own Close or Start, Shut Down action and verify the stop line
before stopping the cached app for a cold test. Android registers USER's
session-end hook for desktop exit. The host logs the guest session
flags. A reboot starts a new desktop process after the journal is flushed
and the old native worker exits.

The same display transform drives pointer coordinates and USER frame
publication. The adapter uses physical keys and single-touch left drag.
FEX handles Win32. The shared dual-CPU adapter switches to the pinned
Unicorn engine for segmented 16-bit calls and returns to FEX with the
same guest memory. Regenerate dependencies before building after a CPU
change. The desktop builds and Android share their patch functions and
use separate source and object directories.

## DirectDraw and Direct3D

Build the repository fixtures with tools/d3d_demo.py and the compiler
arguments in tools/test_ddraw_flip_pace_host.py. Put the EXEs on the
private guest drive. Close the guest after each run and use a fresh host
process. On the dedicated AVD use these examples for a direct launch.

```sh
python3 -B platform/android/launch.py 'C:\PORTTEST\FLIPPACE.EXE' --guest-hz 120 --measure
python3 -B platform/android/launch.py 'C:\PORTTEST\DEMO3D.EXE' --args 'still gamma=150' --measure
```

Record FLIPPACE.TXT under drive C for each rate. Compare the times with
tools/test_ddraw_flip_pace_host.py. The app reports guest flips, submitted
Vulkan work, draws, readbacks and compiled guest blocks as cumulative counts.
The displayed field counts successful Android posts since the previous sample.
One dedicated window worker consumes the latest image while the CPU continues
servicing guest waits. A window teardown joins that worker. The guest demo's
overlay has a static backend label. Use the actual provider name and counters
from the same process. Guest debug strings are opt-in through --measure.

For pixel comparisons, save portrait AVD captures or phone guest-only
4:3 crops as stage5-<mode>.png, replacing spaces in mode by hyphens.
Use still, still plain, still wbuffer, still stateblock, still hal,
still gamma=150 and window. Save each process's Neo98 log as <pid>.log and
write each hyphenated mode followed by a space, PID and a space with the
feature report into scenes.log. Keep captures and logs in ignored local
storage. Run with Pillow using the staged 1024×768 windowed desktop.

```sh
python3 -B platform/android/check_demo.py build/android/scenes.log
```

On the Mac ARM64 emulator, 120 flips and vertical blank waits took about
two seconds at 60 Hz and one at 120 Hz. Both that emulator and the physical
ARM64 target passed the scene comparisons, including window clipping and
gamma. The external Direct3D 9 triangle exercised FEX and the shared Vulkan
provider on both devices.

## DOSBox Pure and sound

The dependency builder prepares the repository's DOSBox Pure tree under
build/android/dosbox. Gradle packages its interpreter in libdosbox-pure.so
for the existing libretro provider. AAudio feeds the shared mixer at
44.1 kHz, stereo PCM16 with a 1024-frame block. Switch on --measure to
record session count, queue depth, rendered and nonzero frames.

```sh
nasm -f bin tools/dos_probe_fixture.asm -o build/android/PROBE.COM
nasm -f bin tools/pause_dos_sound_fixture.asm -o build/android/TONE.COM
python3 -B platform/android/launch.py 'C:\PORTTEST\PROBE.COM' --args G --measure
```

With those private fixtures, read drive C's PROBE.OUT at each pause.
Expect T, then 13 on A, then 12 on B. Press C to exit. If the PIF
leaves a Finished window, close it from its title bar after DOSVM reports
code 0. Check the guest stop line and cold-launch TONE.COM. The six-second
PC speaker test should generate nonzero mixer output and exit normally.
Repeat after a cold launch to check that the DOS box starts cleanly.

## Fullscreen games

A direct launch resolves the working directory on private C. To keep Windows running after quitting a game, select
`desktop` and double-click the installed shortcut. Explorer starts the
game as a child. Direct launch makes the game the session's main process. Give the
guest its normal program exit before restarting the debug process.

```sh
python3 -B platform/android/launch.py 'C:\Program Files\Microsoft Games\StarLancer\Lancer.exe' --measure
```

Use `--desktop WIDTHxHEIGHT` to set the starting Windows desktop and
advertise that display size to the guest through the shared host. The
setting applies at each launch until you select a target without the
option. The existing Windows resolution in the registry stays available.
Use a width from 320 to 4096 and a height from 200 to 4096. Supported
game modes also depend on the guest driver and game.

For a fullscreen resolution test, exit the game and save its private
`starlancer.ini` first. In the game's installed folder, change only
`Xres` and `Yres` under `[Device]`. For example, use `Xres=1280` and
`Yres=1024` with `Windowed=0` and launch with a matching desktop.

```sh
python3 -B platform/android/launch.py 'C:\Program Files\Microsoft Games\StarLancer\Lancer.exe' --desktop 1280x1024 --measure
```

With `--measure`, the startup `desktop` field reports the Windows
desktop and the per-second `mode` field reports the active guest screen
in width, height and bits per pixel. Verify the mode during the mission.
The game's title screen uses 640×480 even at higher flight resolutions.

### Fullscreen desktop and games

The guest enters immersive mode on focus. Android's status and navigation
bars hide so Windows can receive taps across the whole picture. Swipe
from the top or bottom to show Android controls temporarily. On the first
run Android may show a fullscreen tip. Returning from Home restores
immersive mode. Neo98 centers the guest at its original aspect ratio.

### Touchpad and touchscreen

The adapter centers the Windows picture and maps Android coordinates into
the current Windows mode. A game can switch to 640×480 on a 1024×768
desktop. The Windows desktop uses absolute pointing. Tap an object to click
it directly, or hold and move to drag.

When a game acquires the mouse exclusively through DirectInput, Neo98
captures the pointer inside the focused game window. Android hides its
arrow. The game draws its own cursor. Slide on the keyboard cover to steer,
lift to reposition and tap briefly to click. The adapter rotates portrait
pad axes for a landscape cover and doubles captured pad travel before
scaling to the guest mode. Relative mouse movement keeps
working at the edges. Home releases capture and returning to the game
requests it again. The Windows desktop uses the normal Android arrow.

### Right-click in Windows

Tap the picture with **two fingers** and lift both within half a second.
The desktop opens the context menu at the first contact. In a game using
relative input the tap acts at the game's cursor. A third finger opens
Machine and cancels the pending tap.

Use the mouse's right button or the keyboard cover's secondary click
at its current pointer. Cover gestures such as a two-finger tap
or lower-right press work when Android reports a secondary button. The adapter
preserves the button during movement and releases it on cancellation or
loss of focus.

Use the screen like a trackpad in exclusive games. Swipe to steer, lift to
reposition the finger and tap anywhere inside the picture to click at the
game cursor. Hold still for 150 ms before swiping to drag with the primary
button held. A short click holds the button across guest polls. The
`--measure` log reports each source and relative step in guest pixels.

Android keeps the screen awake while the guest activity is resumed. Home
and normal exit release the window request. System timeout and Windows
power preferences stay under their usual controls.

Run the host movement regression from the checkout root.

```sh
clang++ -std=c++20 tools/test_android_pointer_motion.cpp -o build/android/test-android-pointer
build/android/test-android-pointer
```

### Desktop resolution

Android remembers **Use 1280 × 1024** for each normal launch. It starts
unchecked. The shared display driver adds that mode to Windows for the
session and starts at that size. The toggle is an Android preference.
It leaves the Windows registry resolution and game configuration alone.
Windows Display Properties can still save changes you make inside Windows.
Safe mode skips display overrides. A developer launch with
`--desktop 1280x1024` supplies the default until you choose a value.
Other explicit developer sizes take precedence on ordinary boots.

1280 × 1024 uses a 5:4 picture. On a landscape tablet, this leaves wider
side margins than a 4:3 desktop. Games can switch to their own modes.

### On-screen FPS counter

Open the menu with three fingers or Back. Select **System → Video** and check
**Show FPS counter**, then close the menu. The first reading appears at
the upper left after about a second of running time. Clear the checkbox
and close to remove it immediately. This works from the Windows desktop
and during a game. The choice is saved on the Android device.

For debug launches, `--fps` supplies the initial default until the user
sets the checkbox. A saved menu preference takes priority.

```sh
python3 -B platform/android/launch.py 'C:\Program Files\Microsoft Games\StarLancer\Lancer.exe' --fps
```

**FPS** counts successful posts to the Android window. The presenter can
skip queued images or post a repeated picture. **DX** counts DirectDraw
updates across the Windows session, including flips and primary surface
blits by games opened from Explorer. If several applications update the
display, their activity contributes to the same DX reading. Both rates
use elapsed time and restart sampling after a pause. Neither measures
unique displayed images or individual Vulkan commands.

The presenter draws the text on the final Android buffer after scaling.
Guest textures, readback images and guest screenshots stay clean. The
counter also works on the software path. Use `--measure` independently
to capture provider identity, draw activity, display mode and timing in
Logcat. For actual presentation intervals, follow the procedure below.

### Flight measurements

Collect only the activity's log and mark the first controllable cockpit
time. The input and provider diagnostics require --measure. Save private
game evidence under build/android. Each displayed value counts posts to the
Android window. The frames counter belongs to the initial process, so when
using the desktop shortcut, inspect the process-wide Vulkan counters too.

```sh
adb logcat -d --pid="$game_pid" -s Neo98:I > build/android/flight.log
python3 -B platform/android/frame_summary.py build/android/flight.log 21:05:45
```

To collect individual display intervals, identify this activity's layer in
`adb shell dumpsys SurfaceFlinger --list`. Poll `--latency` with its exact name
about once per second throughout play. Keep complete three-column dumps
or just unique, valid actual-present timestamps in nanoseconds. Pass the
file using --presents. The time series covers the capture period, which
can differ from the marked flight. A polling gap can also lengthen an
interval. Keep it separate from the per-second app measurements.

On the Mac ARM64 emulator, a five-minute interval of steering and firing averaged
25.79 posted frames/s. On an ARM64 Android phone, 130 seconds of active
combat averaged 59.57 posted frames/s. The timed round returned to the
menu on the phone. Both guests exited normally and reached the menu again
in a new process. Timed rounds can end before five minutes. Record the
intro, elapsed flight time and exit reason separately.
