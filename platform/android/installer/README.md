# Windows 98 SE installation on ARM64 Android

Start with the [native prerequisites and runtime build](../README.md#native-android-build).
Use JDK 17, an absolute ANDROID_HOME, the Android NDK, Gradle and the
LLVM host tools that [build the wizard](../../../tools/build_setup_helper.py).
Install Python 3.13 or later and bsdtar for package extraction. Keep the
dependency cache under ignored `build/android`. The current host build
uses Apple Silicon.

From the checkout root, after preparing the Android runtime with
`python3 platform/android/dependencies.py`, use one of the following.

```sh
# A separate package and destination for phone testing
sh platform/android/installer/build.sh -Pneo98IsoTest

# The regular development package
sh platform/android/installer/build.sh
```

Each command writes the debug APK under `build/android/app/outputs/apk/debug`.
Copy it to a new name before building the other configuration. The isolated
build has its own private startup settings and uses `Documents/Neo98-ISO-Test`.
The regular build uses `Documents/Neo98`. ZIP import and ISO setup refuse
to replace a machine that already exists.

## What runs on the phone

The activity offers an ISO and a product key or an existing Mac installation
ZIP. The [installer service](../src/main/java/org/neo98/android/InstallService.java)
owns the ISO job and reports progress to the visible activity. The key goes
to the worker's standard input. The private directory under no_backup holds
the staged ISO, disk, helpers, temporary answer file and conversion output.
The original CD stays in the user's folder.

While Setup is visible, the [display](../src/main/java/org/neo98/android/SetupScreen.java)
requests one QEMU frame about every two seconds. Portrait places the guest
below the progress panel. Landscape places the guest on its right. Rotation
reuses the running VM. The display is read-only. The Android worker skips
capture from the first hard disk boot until the wizard helper confirms
Finish. The status panel continues to show serial events during registration.
Run `python3 -B platform/android/installer/test_preview.py` to check this rule.

[The worker](worker.c) embeds the arm64 build of CPython. It runs only the
[packaged assistant](install.py) with the same setup, ISO profiles, helper,
disk importer and registry logic as the Mac. QEMU emulates a PC for Setup.
Each reboot starts a new process with the persisted disk. Progress comes
from COM1. The helper identifies the wizard controls in Windows. The
existing Neo98 runtime takes over at the first desktop.

The installer checks the completed machine and copies the files into a
temporary sibling on shared storage. Both paths use [MacMachine](../src/main/java/org/neo98/android/MacMachine.java)
to validate the drive and registry before publishing. Private temporary
files are removed on success, failure and cancellation. An abrupt OS kill
can leave private work until the next attempt. Shut down Windows before
copying or moving the machine. Keep the CD, registry and drive private.

## Dependencies and scope

The package uses a debug-signed ARM64 build. [prepare.py](prepare.py)
stages the [CPython Android package](https://www.python.org/downloads/),
the boot firmware, the native QEMU process and tools. Each native executable
comes from the APK's extracted library directory. Versioned ELF names in
the private setup workspace link to those APK files. The helper runs inside
the emulated x86 system. The APK contains no Windows installation media
or product key.

The [probe package manifest](../setup-probe/probe-packages.txt) pins the
Termux QEMU dependencies and [packages.txt](packages.txt) pins the FAT
and cabinet tools. Keep matching archives in `build/android/debs` since
mirrors rotate. The pins lock the byte hashes used by this local build.
See the [boot probe](../setup-probe/README.md) for the boot regression.
Use the debug APK for private testing. A public release still needs a
source and license inventory, reproducible source archives, and verification
on a 16 KiB page device. The S24 Ultra test uses 4 KiB pages.

## Verification

Run the import tests on the build host with the JDK on PATH.

```sh
work=$(mktemp -d)
javac -encoding UTF-8 -d "$work" platform/android/src/main/java/org/neo98/android/MacMachine.java tools/MacMachineTest.java
java -cp "$work" org.neo98.android.MacMachineTest "$work"
```

For wireless ADB, select the device in `adb devices -l`. Install the
isolated APK with `adb install -t` and grant All files access to that package
in Settings. Copy a full Windows 98 SE installation ISO to a folder under
Download. Test the selection, invalid media and cancellation before doing
a fresh installation. Verify the setup helper's milestones and the first
Explorer desktop. Close the guest cleanly and launch a second time. Check
that setup artifacts are absent and both drive indexes and the registry
are available. Keep all private media and credentials away from CI.
