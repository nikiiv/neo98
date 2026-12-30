# ARM64 emulator smoke test · 2026-12-27

**Passed for the Mac environment.** Baseline `e4030fd`. The test ran Android Settings on the stock system image. No Neo98 APK, guest machine, game or native rendering code was involved.

| Check | Observed |
| --- | --- |
| Host | Apple M2 Max, Hypervisor.Framework available, JDK 17 |
| Tools | Android Emulator 37.3.10.0 build 16970787, platform-tools 37.0.3 |
| Virtual device | Neo98_API36_ARM64, Pixel 6 profile, 1080 × 2400, default ARM64 image revision 2 |
| Cold boot | 19,033 ms reported by emulator, sys.boot_completed = 1 |
| Guest | Android 16, API 36, arm64-v8a only, aarch64, 4096-byte pages |
| Build | BE2A.250530.026.D1 / 13818094, userdebug/test-keys |
| Graphics | Host GPU mode, MoltenVK fallback because Metal4 was unavailable. Guest vkjson reported Apple M2 Max, Vulkan 1.3.0, VK_KHR_android_surface and VK_KHR_swapchain |
| Interaction | Settings opened, swipe and tap opened Android version, Back returned to MyDeviceInfoActivity |

[View the captured Android version screen](android-16.png). Enumeration alone does not establish swapchain creation or drawing. A 16 KiB guest and physical GPU remain untested. This emulator was shut down after capture. Its AVD remains installed.

## Repeat on the Mac

The SDK is installed at the standard macOS location. Use a free even port and adjust the serial if 5580 is taken. For a fresh host, install [command-line tools](https://developer.android.com/tools/sdkmanager), platform-tools, emulator and `system-images;android-36;default;arm64-v8a`. [Create the AVD](https://developer.android.com/tools/avdmanager) only if missing.

```sh
export ANDROID_HOME="$HOME/Library/Android/sdk"
export JAVA_HOME=$(/usr/libexec/java_home -v 17)
export PATH="$ANDROID_HOME/cmdline-tools/latest/bin:$ANDROID_HOME/platform-tools:$ANDROID_HOME/emulator:$PATH"
export ANDROID_SERIAL=emulator-5580
emulator -accel-check
emulator -list-avds | grep -Fxq Neo98_API36_ARM64 || \
  echo no | avdmanager create avd -n Neo98_API36_ARM64 -k 'system-images;android-36;default;arm64-v8a' -d pixel_6
mkdir -p build/android-smoke
cd build/android-smoke
emulator -avd Neo98_API36_ARM64 -port 5580 -no-window -no-snapshot -no-audio -gpu host > emulator.log 2>&1 &
for i in {1..120}; do
  [ "$(adb shell getprop sys.boot_completed 2>/dev/null)" = 1 ] && break
  sleep 1
done
adb shell 'getprop sys.boot_completed; getprop ro.build.version.release; getprop ro.build.version.sdk; getprop ro.product.cpu.abilist; getconf PAGE_SIZE; uname -m'
adb shell cmd gpu vkjson > vk.json
adb shell am start -W -a android.settings.DEVICE_INFO_SETTINGS
sleep 1
adb shell input swipe 500 1900 500 640 550
sleep 1
adb shell input tap 209 1000
sleep 1
adb exec-out screencap -p > version.png
adb shell input keyevent KEYCODE_BACK
adb emu kill
```

Check boot completion before interpreting later results. The coordinates apply to this profile and image. If Settings changes, inspect a fresh screenshot before tapping. See [emulator options](https://developer.android.com/studio/run/emulator-commandline).

### Later device coverage

The [USB run](TRACKER.md#usb) verified Android 16 on physical ARM64 with
4096-byte pages and a hardware Vulkan device. The [game test](TRACKER.md#stage-8)
used the same two targets. 16 KiB validation remains DEFERRED. The smoke
commands above cover a dedicated AVD. Specify the serial for each adb call
when both targets are online.

## Gamepad and flight controls

Use a disposable Windows drive for the emulator. On the tablet, verify
that the owner has left the guest closed before installing in place. Check
the machine selector, settings and registry digest before launching.
Capture evidence in the ignored build/android/menu directory. Include the
Android build, controller model, Android device ID, Windows display mode,
guest PID and whether the events were physical or injected.

1. With **Show controller in Windows** off, launch Windows and run
   `control.exe joy.cpl`. Verify zero attached controllers on a clean
   profile. Test input must still work. Hold View+Menu 500 ms. Check that
   the panel opens with the guest paused. RB opens Gaming → Gamepad from Machine.
   Test the preview and release every control. B returns to settings.
2. Enable exposure and check Gamepad in slot 1 with status OK. Select
   Flight Stick and click Refresh in Gaming Options. One new name should
   replace the old name. Adjust both dead zones and the trigger threshold with the
   D-pad, both profile defaults and the saved values after restarting.
   The Android readout and guest polling cover the controls missing from
   the Windows Test page. See A60.
3. With the host-device fixture in tools/host_devices_fixture.c as an API reference, enumerate attached
   devices with DirectInput 7. Expect type 0x404 or 0x304, six axes, ten or
   twelve buttons and one POV. Acquire with a window owned by the test,
   poll, then read the six axes, POV and button bytes. Compare joyGetPosEx.
   Press A+B, upper-right, half LT and full RT. Expect mask 3, POV 4500 and
   separate trigger axes. With trigger buttons enabled expect mask 3075.
   Check dead zone, held throttle, short Menu and View taps and the chord.
   Pause with the sticks held. Navigate the overlay and check for guest
   button events after resuming. Unplug, reconnect and check ID 1.
4. Open Flight Stick before launching StarLancer from the Windows shortcut.
   Check Control Devices, choose Instant Action and wait for the mission
   timer to appear. Fire A in bursts, move both axes, test rudder and
   sweep the throttle. Record controls, responsiveness, FPS, disconnect
   behavior and screenshots during combat. Leave Mission, quit to Windows
   and perform a normal shutdown. Retain the guest stop line.

### Flight Stick D-pad buttons

Open Gaming → Gamepad. Flight Stick starts with the eight-way hat. Check
**Use D-pad as buttons** and verify Up, Right, Down, Left report 13–16 in
Test input. Hold up-left and both triggers. Expect 11, 12, 13 and 16
simultaneously. Return with B. Clear the LT/RT button option and check the
range becomes 11–14. Up-right now means 11+12. Check D-pad navigation
outside Test input and confirm zero additional presses reach Windows when
leaving the panel. Reopen a guest probe after each layout change. Verify
six axes, zero POVs and the expected 14 or 16 buttons in DirectInput. Switch
to Gamepad and verify a single POV again.

## Synthetic menu test

Use the API 36 emulator above or a disposable API 36 x86-64 AVD.
The test APK has a separate package, org.neo98.android.paneltest, and
no launcher entry or storage permissions. The test clears only its own
preferences and sends commands to a test consumer. Never install an
operating system or supply private inputs for this check.

From the checkout root with JDK 17, Gradle 8.11.1, the [Android SDK
packages](../../platform/android/README.md) and adb on PATH, run

```sh
export ANDROID_SERIAL=emulator-5580
export GRADLE_USER_HOME="$PWD/build/android/gradle-home"
gradle -p platform/android/panel-test --no-daemon --project-cache-dir "$PWD/build/android/panel-test/cache" assembleDebug
bash platform/android/panel-test/run.sh
```

The runner requires PANEL PASS and Android instrumentation result -1
(RESULT_OK). It saves panel.log and nine dialog renders in
build/android/panel-test/results. Inspect Operations, Input, Drives,
Gaming, System, Scrolled, Adjust, Slots and Confirm. The synthetic events
cover controller buttons, a held joystick HAT axis and release, and
keyboard tab shortcuts. The fixture checks that selected tabs and pages
have recessed edges and other buttons have raised edges. It also checks
the separate focus ring on first open, page
memory, wrap and list limits, disabled rows, slider staging, slot columns,
modal cancellation and visibility of the last Video option. It waits
for dialog window focus before holding the axis because the activity
releases held inputs during window handoff. No controller pairing is
required. See the [control table](../../platform/android/README.md#machine-menu).

CI provisions the emulator separately
in the android-panel job. The app uses the production Java sources,
native Controls::Bind and JNI command queue. It replaces the Windows
worker, so the results prove menu wiring through command delivery only.
The [host suite](../performance/experiments/EXP-042.md) tests the native
policies, FEX and offscreen Vulkan independently.
