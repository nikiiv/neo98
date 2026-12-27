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
