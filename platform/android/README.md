# Native Android build

Use JDK 17 and Gradle 8.11.1 on Apple Silicon or Linux x86-64.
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
and contains one arm64-v8a library. Start a dedicated API 36 ARM64 AVD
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

## Private installation (Stage 4 in progress)

The debug launcher reads an app-private selector. Without one it runs the
native probes. Smoke testing requires an idle debug installation. Use a
dedicated emulator with enough private storage for a writable installation.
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

The staging tool holds the existing machine lock through the snapshot.
It streams an anonymous local archive into a fresh private directory and
checks the journal digest before publishing the machine. It refuses to
replace an existing import. The writable emulator copy survives reinstalls
with the same signing key. Keep the emulator and its backups private.
The computer's drive files and registry are outside the APK. Select
`probes` when returning to the hardware tests.

## Installed guest acceptance on the Mac emulator

Stage 4 ran against one closed-machine snapshot with the registry journal.
The direct process opened Notepad through FEX. It saved the two-line text
under My Documents. The Explorer process opened that file through its
association in Notepad, including the saved Word Wrap setting. Use the
guest's own Close or Start, Shut Down action and verify the stop line
before stopping the cached app for a cold test. Android registers USER's
session-end hook for desktop exit. A guest reboot request ends the debug
session and reports the flags for the host. A restart is a new process.

The same display transform drives pointer coordinates and USER frame
publication. The adapter uses physical keys and single-touch left drag.
Current build coverage includes Win32 with FEX. Win16 fallback, saved
machine state reload and the DOS core require separate ports.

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
