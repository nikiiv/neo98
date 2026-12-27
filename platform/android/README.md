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
and a successful retry after changing page rights. See lifecycle.log.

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

Runtime linkage and missing-data rejection have emulator coverage. Installed
guest launch, keyboard and touch delivery, and restart persistence await a
closed source. The adapter uses the Linux session, software USER frame
publication and the host Vulkan backend. This debug build selects FEX for
Win32. The 16-bit fallback, state reload and DOS core require separate ports.
