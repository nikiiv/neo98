
# Android port decisions · 2026-12-27

## ADR 1 · Host entry point

Use a standalone Gradle project under platform/android. Desktop CMake is
configured for Linux x64 and tool discovery assumes a native compiler. An
NDK NativeActivity gives explicit ownership of the window lifecycle. All
cross-compiled libraries, caches and shader outputs live under build/android.
Use the Mac FEX pins, validation and patch sequence with distinct source
and object directories. The Android delta applies after those patches.
The current compiler requires NDK r29 for libc++ atomic_ref.

## ADR 2 · Guest memory

Retain the CPU adapter's two 4 GiB views, 4 KiB guest rights and original
invalidation path. A sparse anonymous memfd backs private guest pages with
two MAP_SHARED views. Punch out previous bytes on reuse. For caller storage,
the runtime uses the same memfd provider as Linux. FEX resolves the owning
fd and aligned offset for both mappings. A translated guest store through
one alias reached the host and a second mapping. Remapping a private page
there cleared exactly one view. Android parses ESR and FPSIMD in the
signal frame and chains unrelated faults. Validate 16 KiB hosts separately.
Translation counters and budget callbacks give distinct compilation and
execution evidence. [Probe results](../execution/TRACKER.md#stage-2).

## ADR 3 · Rendering

Use VK_KHR_android_surface in the same swapchain presenter that Linux uses
for X11. Keep Linux DMA-BUF output platform-specific. Build shaderc from
the pinned NDK source and link it statically, accepting extra APK size to
preserve generated programs without relying on desktop search paths.
Compile the repository's fixed shaders on the build host. The fixture
exercises both paths and compares GPU memory and the displayed image.
[Probe results](../execution/TRACKER.md#stage-3).


## ADR 4 · Session and staged machine

Reuse the existing Linux session for Windows content tables, host volume,
registry journal, clock, font, application and child processing. A worker
owns the application. Android callbacks pass window and queue lifetimes
under a mutex. The initial CPU display path converts USER pixels to RGBA.
Generated API declarations stay under build/android/generated, away from
desktop output. The debug adapter uses an app-private selector and an
offline session. The stage script requires the named emulator and holds
the original desktop lock while making its anonymous local archive. It
imports to a fresh directory, checks the journal, then renames it into place.
Android backup is off. [Results and remaining work](../execution/TRACKER.md#stage-4).


## A18 · Guest refresh and Android publication

BufferQueue lock and post can occupy a refresh cycle. Tracing the shared
DDHAL showed the worker returning from short waits a physical refresh late.
The Android presenter copies one completed BGRA image into a replaceable
slot. The consumer swaps in a spare allocation and performs scale, channel
conversion, lock and post away from the guest. The current trade is two
image buffers and a copy per dirty display interval. Overloaded panels can
skip intermediate images. Only successful posts count toward displayed.
Surface callbacks synchronize shutdown before releasing the native window.
Vulkan still performs the shared rasterization and readback. The standalone
swapchain probe remains a separate test. See A18 and execution Stage 5.

## A07 · DOSBox Pure library and sound

Desktop providers build a different image of libretro per slot because
globals and callbacks belong to one instance. Android packages the existing
patched machine as an ARM64 shared object with the libretro entry points
from the host export list. android_dlopen_ext resolves the signed native
library in the app namespace. FORCE_LOAD asks the loader for a distinct
image. This avoids copying code out of the APK. Test one foreground slot
first. Keep interpreter mode with DISABLE_DYNAREC until DOS acceptance and
memory lifecycle work are complete. AAudio calls the existing common stereo
mixer at 44100 Hz. Session shutdown releases DOS before unregistering the
output provider and join protects Activity teardown. See Stage 7 captures.


## ADR 5 · Segmented calls during Win32 execution

A29 reproduced on the first direct game launch. FEX started correctly.
The shared dual engine can encounter a far return into a segmented context while a
Win32 process is running. Build the pinned desktop Unicorn patches for
x86 guests only with the NDK under build/android/unicorn. Link the static
archives into the Android runtime and use the shared CPU factory. This
costs APK space and a second engine build. It preserves the existing
memory, register transfer and return paths and keeps normal PE code on
FEX. Distinct from DOSBox Pure. Game startup and control now work on two
devices. Separate coverage of general Win16 applications remains open.

## ADR 6 · Input during display mode switches

The letterbox and stretched canvas map the Android pointer into the
active Windows mode. Absolute events drive USER on the desktop. Hold
simple clicks across guest polls to preserve the edge even when Android
delivers the whole tap at once. The initial solution used the guest
pointer as a relative origin. ADR 7 supersedes that part for exclusive
applications. See A30 and A41.

## ADR 7 · Keep Android motion separate from guest cursor warps

The cover reports motion in Android display coordinates, including the
system pointer's speed setting. Convert absolute samples into guest pixels
before differencing. This retains subpixel travel across samples. An exclusive
DirectInput application can leave the Windows cursor stationary or warp it
every poll. Resolve relative motion in the Android adapter and keep the
existing raw motion interface shared across hosts. See ADR 9 for exclusive hardware input.

Screen contact in exclusive mode behaves like a trackpad. A new swipe
establishes an anchor. A short tap clicks at the current software cursor
because the guest's hidden pointer cannot locate the game's own cursor.
An earlier attempt to aim on release still produced 253-pixel jumps.
A short drag moves without a press. Holding first allows dragging or fire.
These rules leave desktop tapping and keyboard handling alone.

## ADR 8 · Foreground display wake policy

The Android native guest window adds KEEP_SCREEN_ON at resume and removes
it at pause. The native probes use their own lifecycle. The OS owns lock
and power transitions. The port leaves the guest's USER idle timer, display
power states, registry and Windows screen saver handling in effect. See A42
and the [Android guidance](https://developer.android.com/develop/background-work/background-tasks/awake/screen-on).
## ADR 9 · Capture the hardware pointer during exclusive DirectInput

Use the focused decor view's requestPointerCapture and releasePointerCapture
on changes of exclusive mouse ownership. The game loop signals the UI looper
with eventfd. Focus loss releases the request and regain reapplies the latest
state. Capturing hides the Android arrow and avoids the travel limit of
a hidden but display-bound system pointer. Desktop USER uses absolute input.

Android 16 on the tablet reports captured cover contacts in pad coordinates.
Anchor on contact, carry fractional travel across samples and map physical
buttons independently of finger contact. Captured relative mice supply
movement packets, including batched history. Clamp the reported guest point
to its mode while preserving further relative travel. See the [Android view
API](https://developer.android.com/reference/android/view/View#requestPointerCapture())
and [motion samples](https://developer.android.com/reference/android/view/MotionEvent).
## ADR 10 · Preserve stroke weight at fractional desktop zoom

The Windows bitmap font is already rasterized in the guest. Apply area
coverage to the completed desktop in the Android presenter. At each edge
the fraction of an output pixel crossing into the next guest cell gives
the blend weight. A flat pixel stays flat and an integer enlargement stays
exact. Preserve point sampling in exclusive DirectDraw and alternate modes
to avoid filtering the guest's own scaled images. Select the policy on
the guest thread with the posted frame. Keep overlay, input, GDI, fonts
and surface readback independent of presentation. See A46.

## ADR 11 · Mac ZIP import and a file-manager-visible machine

Use the primary profile's Documents/Neo98 folder for the live C tree and
its matching C.registry. These are native paths. The shared filesystem,
registry and DirectDraw code can open, seek, rename and enumerate the same
objects the user sees. A document-tree URI would require a document backend
for the existing POSIX runtime. Keeping a private master copy would risk
divergent saves. The owner selected an internal ZIP browser and Android's
All files access setting. This grant applies broadly to shared storage.
The normal launcher checks it before use. The APK requests no network
access. Assess store distribution separately against the
[Android storage rules](https://developer.android.com/training/data-storage/manage-all-files).

Use framework Java for Settings, file listing, ZIP parsing and progress.
Keep the NDK NativeActivity, ABI and host volume providers. The app extracts
regular files into a new sibling of the public folder. Check the names,
sizes, checksums, journal signature and Windows payload before publishing.
Skip AppleDouble metadata but include the hidden guest indexes. A retry
cannot merge with an existing machine. The ZIP remains a separate backup.

Android's emulated shared volume rejected flock with ENOSYS. Give the
common session a lock base on the app's local filesystem. Each Android
profile has one installation under this package. The lock coordinates
sessions of this host. Back up or edit the drive only while the machine
is shut down. The Linux default remains the lock next to the drive.
See A49 and A50.
## ADR 12 · Android Machine controls and guest lifetime

The Android Activity receives Back and renders the modal panel. Native
input handles the touch chord and physical keyboard. Pass actions to the
guest worker between pumps. It releases held input and capture, pauses
Windows and DOS, and attenuates audio before taking commands. Serialize
medium changes here using the shared folder and CD providers, the device
broadcast, CD audio back end and DOS drive table. The user can remember
an external D or E. Internal D is always the boot fallback and the empty
optical drive retains E. Reject a live switch with outstanding guest files
or a running DOS machine. Only successful mounts update preferences.

Each restart needs a fresh process. Files::System stores borrowed providers
for process life and USER retains boot state. Recreating NativeActivity
reused both, causing A51 and A52. A private relay activity in :restart waits
for the old activity process to exit via a binder death callback. Native
teardown joins the worker before process exit. The relay passes a one-shot
desktop boot selection. This costs a cold launch and avoids a runtime-wide
reset contract across all hosts. See [the emulator and tablet results](../execution/TRACKER.md#android-machine-overlay).
## ADR 13 · Ethernet transport and Windows wireless visibility

The Network menu reuses LinuxHost's POSIX provider and the Mac's live
SetOnline and SetListen policy. The Windows Ethernet device and Winsock
use Android routing even when the Wi-Fi tray is absent. Safe Mode skips
the network drivers. Use the Mac defaults. The IPv4 label follows the
Mac's selection, preferring a gateway over another non-loopback interface.
LAN opt-in affects future wildcard binds. Existing sockets keep their
addresses and explicit binds follow the shared host rules.

Expose the shared AH_WIFI device protocol through an Android-only
HostDevices provider. Wait for Explorer before requesting the imported
Windows utility. It draws the tray icon, sorted selection, strength,
connection status and refresh command. Read scans only in the foreground
when opted in. The Android activity publishes a bounded wireless snapshot.
The provider retains a generation counter across removal. DeviceIoControl
queues only an action number. The Android worker invokes Java after it
returns from the translated guest pump. See A55 and A56.

Android's [scan rules](https://developer.android.com/develop/connectivity/wifi/wifi-scan)
require precise foreground location and enabled Location services. The
[system Wi-Fi panel](https://developer.android.com/reference/android/provider/Settings.Panel#ACTION_WIFI)
handles radio and association requests. The guest cannot change the whole
tablet's configuration silently. Applications do not get saved wireless
secrets. Check [the API 36 runs](../execution/TRACKER.md#android-network-menu).

## ADR 14 · One Windows controller per Android machine

**Accepted.** Controller support starts off. A machine preference exposes
a virtual controller even if Android has no paired device at boot. Windows
98 games often enumerate once. Reserving slot 1 across Bluetooth sleep
keeps bindings and the throttle intact. Store the selected Android input
descriptor because Android can change the numeric ID after reconnect.
The owner can explicitly choose another pad.

NativeActivity returns joystick and gamepad events to the window. The
activity and its dialog share one UI-thread input mapper. The menu uses
its own test state so testing or navigating while paused cannot fire in
a game. A snapshot of six axes, buttons and POV travels over JNI. The
existing host-device provider publishes that snapshot under the same lock
as wireless state. Scan generations and radio power stay independent of
the pad. Windows polls the existing WinMM and DirectInput implementations.
The shared capture pump handles legacy joySetCapture window notifications.

Two additional flag bits select JOY_HWS_ISGAMEPAD and JOY_HWS_ISYOKE in
the existing OEM configuration. DirectInput in the Windows installation
reported 0x404 and 0x304. The usage bit for a rudder instead yielded 0x504.
See A58. A single Android OEM identifier lets the guest remove the slot
on explicit disable without deleting an existing custom joystick. The ABI
layout is unchanged. Android pairs devices and supplies normalized inputs.
Each profile keeps its own trigger-button preference.

Flight Stick optionally converts the D-pad to four buttons, clockwise
from Up. The virtual device reports no POV in that layout. Diagonal
input holds two buttons, so a four-way binding works at diagonals too.
Append the controls after the active buttons, giving the guest 14 or 16
contiguous buttons. The trigger checkbox updates the displayed range.
The D-pad continues to navigate the dialog from the Android event.
