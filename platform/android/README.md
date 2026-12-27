# Native Android build

Use JDK 17 and Gradle 8.11.1 on Apple Silicon or Linux x86-64.
Set ANDROID_HOME to the SDK root and put platform-tools on PATH.
Run from the checkout root. Install the SDK packages once.

```sh
sdkmanager 'platforms;android-36' 'build-tools;36.0.0' 'ndk;29.0.14206865' 'cmake;3.31.6' platform-tools
python3 platform/android/fex.py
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
first.png and second.png under build/android. This probe uses CPU window
buffers. The CPU checks run before window creation.

The FEX cross-build uses Python 3.10+, patch and the SDK Ninja. Re-run
fex.py after changing FEX patches or pins. It prepares sources and static
libraries in build/android/fex. Both NDK and Gradle select native API 35,
the highest level in the pinned sysroot. The APK requires API 36.

The debug activity runs the patched FEX backend on creation. The test
requires block addresses, the result of x86 call/return and conditional
branching, a second result after code invalidation, a rejected guest store
and a successful retry after changing page rights. See lifecycle.log.
