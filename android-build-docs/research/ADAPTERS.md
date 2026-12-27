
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

Scale the Android contact into the letterboxed canvas first. Use the
shared screen transform to get current guest coordinates. For exclusive
mouse programs, calculate motion from the guest cursor, which can recenter
between packets. Emit a stationary delta on button changes. Android can
batch an entire tap between input polls. Allow 40 ms for motion and at
least 48 ms for a sampled press on a simple tap. Start a drag as soon as
movement passes the threshold. On cancellation or loss of activity,
cancel pending edges and release held input. The added tap latency buys
reliable menu selection for both launch modes. See A30.
