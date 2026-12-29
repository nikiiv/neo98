# Two-boot Android QEMU check

Boot an original 512-byte x86 program from a 1.44 MiB floppy. The test
reads a random 2 KiB payload from a read-only IDE CD at LBA 21, writes all
four sectors to the sparse 2 GiB C drive starting at LBA 1 and resets.
A fresh QEMU process boots from C without the floppy and compares the
entire block with the CD. Java checks both serial tokens, each exit code and
the disk bytes before deleting the private test media. The activity must
stay visible until the test finishes. The fixture contains no Windows files.

## Local build

Use JDK 17, SDK 36, Build Tools 36.0.0, NDK r29, Python 3.13, bsdtar and
zip. Use absolute paths. On the original test Mac the dependency cache,
JDK and Android tools are in the ignored build directory. On another host
link `build/android/sdk-local` to an SDK with those components installed.
Start in the checkout root.

```sh
export ANDROID_HOME="$PWD/build/android/sdk-local"
export JAVA_HOME="$(cd build/android/jdk-*/Contents/Home && pwd)"
export PATH="$PWD/build/android/platform-tools:$PATH"
(cd build/android && python3.13 -B ../../platform/android/setup-probe/prepare.py)
sh platform/android/setup-probe/build.sh
adb devices -l
```

Select the target with ANDROID_SERIAL when several devices are present.
Check the test package is absent before installing it on a new device.

```sh
adb shell pm path org.neo98.android.setupcheck
adb install -t build/android/probe/test.apk
adb shell am start -W -n org.neo98.android.setupcheck/.BootProbe
adb logcat -d -s Neo98BootProbe:I '*:S' | tail -5
adb shell run-as org.neo98.android.setupcheck cat no_backup/com1-FLOPPY_CD_WRITE no_backup/com1-IDE_CD_READ
```

Expect `NEO98_PROBE_FLOPPY_CD_WRITE`, `NEO98_PROBE_IDE_CD_READ` and a final
`PASS floppy, CD and IDE readback` for the current PID. Inspect private
`no_backup/qemu-FLOPPY_CD_WRITE` and `no_backup/qemu-IDE_CD_READ` for diagnostics.
Repeat with `adb shell am start -S -W -n org.neo98.android.setupcheck/.BootProbe`.
After testing, remove this disposable APK with `adb uninstall org.neo98.android.setupcheck`.

## What the experiment measures

The test uses the [Termux ARM64 packages](https://packages.termux.dev/apt/termux-main/)
for headless i386 QEMU, firmware and its ELF dependencies. Each package
filename, SHA-256 and selected member is pinned in [probe-packages.txt](probe-packages.txt).
Keep matching .deb files locally under `build/android/debs` as the mirror
rotates versions. The script checks cached files before extraction.
The production build needs a stripped-down source build and a license
and source inventory. Keep this debug APK local.

QEMU is a PIE in the installed APK's native library directory. The APK
extracts signed libraries and runs one fixed command per boot. Versioned
library names are links to these installed files. The activity supplies
a private working directory and captures serial and error files. This
tests whether the Android app can launch the packaged emulator and use
TCG, SeaBIOS, IDE and COM1. See the [installation plan](../../../android-build-docs/planning/ON_DEVICE_SETUP.md)
for the remaining media, conversion and lifecycle work.
