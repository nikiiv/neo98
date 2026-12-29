# Install Windows 98 SE on Android

**Implementation handoff for Sol · High**

**Baseline** `neo98-android` at `e01057f`, including `main` through `6626414`.

**Status** The [ARM64 Android APK](../../platform/android/installer/README.md)
offers **Install from ISO** and **Import a Mac ZIP**. The S24 Ultra runs
Setup with QEMU and the Win32 wizard helper using a user-selected image.
This document records the design, working code and remaining verification.

## Proof on physical ARM64 hardware

1. The [boot fixture](../../platform/android/setup-probe/README.md) started
   on A, read a randomized CD block and persisted it on C over four sectors.
   A second QEMU process booted from C without a floppy and compared it with
   the CD. Both serial milestones arrived and the APK checked every byte.
   The host regression also rejected a one-byte error.
2. The S24 ran the shared ARM64 Python conversion worker on the same freshly
   completed raw installation as the Mac. All 3,655 files matched, including
   hidden indexes and the registry journal. The marker comparison omitted
   the installation timestamp and the platform-specific journal path.
   Temporary test machines and the reference disk were removed.
3. The install activity supports both selection modes. A second debug
   package rejected a truncated ISO and a bad archive, showed recovery on
   a corrupt journal and cancelled a Windows installation during DOS boot.
   The VM exited and the private workspace was removed without publication.

4. The S24 Ultra installed the English bootable Windows 98 SE ISO from a
   Download subfolder. Confirmation started Setup at 17:12. The serial
   helper acknowledged the name, license, key and Finish. Windows reported
   the first desktop at 18:23. Conversion and publication finished at 18:24.
   The native FEX runtime opened Explorer at 18:26. Windows shut down,
   reopened directly on a cold launch and shut down again with status zero.
   The drive, index, registry journal and both Windows hives were present in
   Documents. The installer removed its temporary workspace.
5. The first full run used an activity worker. A second package tested the
   foreground service and the read-only preview. Windows Setup advanced
   across portrait and landscape with the same QEMU PID. Cancelling removed
   the VM and staging directory. The completed machine remained available.
   A German Android installation and a full run with the foreground service
   and preview are still open tests.

## Original design and test plan

The sections below record the starting point for the Android implementation.
Use the [build guide](../../platform/android/installer/README.md) for the
current procedure and paths.

## What is already here

| Area | Entry points and behavior to preserve |
| --- | --- |
| Launcher | [SetupActivity](../../platform/android/src/main/java/org/neo98/android/SetupActivity.java) checks All files access, recognizes an existing machine, browses Downloads and writes private `launch` and `machine.path` settings. [StorageBrowser](../../platform/android/src/main/java/org/neo98/android/StorageBrowser.java) already accepts extension filters. |
| Import | [MacMachine](../../platform/android/src/main/java/org/neo98/android/MacMachine.java) validates the ZIP root, paths, duplicates, capacity, lengths, CRCs, drive index, registry signature and Windows files. It stages a sibling, prepares D and moves the result into place. Keep its legacy index and journal support. |
| Runtime | [guest.cpp](../../platform/android/guest.cpp) reads the private selectors in `StartGuest`, including optional direct-launch settings, and uses an app-local lock base for shared storage. Keep [ADR 11](../research/ADAPTERS.md#adr-11--mac-zip-import-and-a-file-manager-visible-machine) and the existing FEX, Unicorn, DOSBox, Vulkan, controller, network and drive behavior. |
| Desktop installer | [setup_win98.py](../../tools/setup_win98.py) is the reference for media validation, disk preparation, the boot loop and `import_folder(..., user=True)`. [setup_helper.c](../../tools/setup_helper.c) handles guest dialogs. [win98_isos.json](../../tools/win98_isos.json) defines the supported media. |

On macOS, English and German full installs reached the desktop with no interaction after the key was supplied. Both opened the desktop and Notepad on FEX and Unicorn. The merged tree builds the same 4 KiB Win32 helper byte for byte. These observations establish a comparison for Android. They do not prove Android can run QEMU.

## Architecture and alternatives to verify

Keep the Java launcher and the current native runtime. Use a short-lived installer that produces an ordinary machine folder. QEMU emulates a PC only while Windows Setup runs. After publication, Windows runs under Neo98 exactly as it does after a ZIP import.

1. **Java owns the session.** A non-exported installer service owns the single active job, cancellation, progress and recovery. Activities attach to the job. The current activity executor shuts down in `onDestroy()`, so it cannot own a long installation. Start from the visible confirmation screen. Keep the display awake during visible setup. For continued background operation, use a user-visible foreground service with an ongoing notification and Cancel. Verify the [local file processing service type](https://developer.android.com/develop/background-work/services/fgs/service-types), [launch requirements](https://developer.android.com/develop/background-work/services/fgs/launch) and [timeout behavior](https://developer.android.com/develop/background-work/services/fgs/timeout) against the shipping use case. If background execution is unavailable, state that clearly and provide a safe retry. Return to the app for launch if it is in the background.
2. **Give each QEMU boot its own process.** Start with the process launch demonstrated by [BootProbe.java](../../platform/android/setup-probe/BootProbe.java). Package the ARM64 PIE in the signed APK with native extraction enabled and use its installed native library path. Supply a fixed argument list, controlled paths and an app-private working directory. Run it from a coordinator that owns the worker, terminates it on cancellation and drains COM1 on exit. Explicitly test process death, orphan cleanup and reboot handling. Consider a private JNI worker only if the packaged executable cannot satisfy a measured requirement. Keep QEMU global state and signal handling separate from the FEX session.
3. **Reuse the disk conversion code first.** Prototype [embedded CPython on Android](https://docs.python.org/3/using/android.html) in the installer process for the pure Python media, FAT reading and registry logic. Package a pinned ARM64 runtime and only the needed modules. Split desktop command execution behind narrow interfaces for FAT writes, CAB extraction and VM control. Audit imports as well as calls. [Python subprocess is unsupported on Android](https://docs.python.org/3/library/subprocess.html), and [Android restricts execution from a writable app home](https://developer.android.com/about/versions/10/behavior-changes-10). Copying the desktop toolkit into app storage will not work. Never load code from user media into Android.
4. **Build all native dependencies for Android.** Investigate [FatFs](https://elm-chan.org/fsw/ff/doc/mkfs.html) for FAT12/32 creation and writes and [libmspack](https://github.com/kyz/libmspack) for bounded CAB extraction. Prove the resulting images boot before replacing any working desktop backend. If the Python prototype is impractical, measure the reason and port only the conversion layer against the same fixtures. Avoid two independently maintained sets of Windows setup answers.

Keep installation dependencies out of the normal launch path. Lazy-load them only on ISO requests. A missing installer component must leave ZIP import and existing installations accessible.

## Implementation sequence

### 0. Protect existing machines and establish a baseline

- Start from the merged local branch. Run `git merge-base --is-ancestor 6626414 HEAD`. The Android work and helper are already combined. If using a separate worktree, start from this local HEAD and take the draft plan with you. The remote Android branch may still predate the merge.
- Follow [Android build instructions](../../platform/android/README.md#native-android-build). Use JDK 17, Gradle 8.11.1, SDK and Build Tools 36, NDK 29.0.14206865, CMake 3.31.6 and glslangValidator. The Gradle app targets ARM64 API 36. Build a debug test variant with application ID suffix `.isotest`, a distinct label and a separate shared destination such as `Documents/Neo98-ISO-Test`. Keep the Java namespace. Derive the destination and its labels from one configurable path. A package suffix alone does not isolate public storage.
- Prove the merged runtime still launches an existing ZIP fixture on a disposable API 36 ARM64 AVD. Verify desktop, shutdown, relaunch, D and a saved file. Test ZIP without any ISO libraries present. Record baseline APK size, startup time and permissions.
- Inspect both machine layouts before presenting setup. A private `files/machine/C` plus `files/machine/C.registry` with `files/launch` and no `machine.path` is a real legacy installation. Preserve its direct selector and allow its existing launch. Never silently migrate, redirect or overwrite it. Treat partial, inaccessible or conflicting installations as recovery cases. Preserve the current confirmation for a recovered shared machine.

### 1. Prove the two high-risk components independently

| Experiment | Deliverable | Required evidence |
| --- | --- | --- |
| Boot a PC in the APK | Add an Android installer build step alongside [dependencies.py](../../platform/android/dependencies.py). Cross-build the pinned [QEMU sources](../../tools/setup_toolkit.json) for ARM64 Bionic with `i386-softmmu`, TCG, GLib dependencies, pixman and the firmware list from [setup_toolkit.py](../../tools/setup_toolkit.py). Keep the installer separate from `libneo98`. | Run a self-contained boot-sector fixture with no Microsoft files. Show a COM1 token, disk write, reboot, new VM process, readback and clean stop. Test cancellation, crash and a second run in the same app. Check [TCG memory permissions and reboot options](https://www.qemu.org/docs/master/system/invocation.html), [16 KiB alignment](https://developer.android.com/guide/practices/page-sizes), peak RAM and APK cost. Test inside the APK on the AVD and S24. A shell binary alone is insufficient. |
| Produce a real Neo98 folder | Extract the reusable portion of `import_folder(user=True)`. Feed an identical private, completed raw disk and read-only ISO to desktop and Android converters. Use a fixed test clock for time-dependent writes. | Compare relative paths, sidecars, aliases, contents, journal records, locale and markers. Explain any expected differences in timestamps and paths. Launch the Android result twice. Keep real media tests private. Use synthetic FAT and journal fixtures in CI. |

Use the first experiment to settle guest exit reporting. Check how the pinned QEMU main loop terminates, how cancellation requests a flush, and how the coordinator distinguishes reset, shutdown and crash. Record Android-specific patches, source pins, notices and redistribution requirements. Use the existing Termux build only for the local experiment. Keep ISO installation behind a development flag until a complete install passes.

### 2. Prepare a private installation

1. Reuse the storage permission flow and add a source choice when no machine exists. Keep ZIP selection and review. For ISO, filter by `.iso`, verify the file and show the detected edition, language, destination, estimated space and one masked product-key field. Give the user a clear confirmation of the Windows license step before automating it. Provide Cancel and Back. Do not retain the key in saved activity state, preferences, intents, process arguments, telemetry or logs.
2. Freeze the selected input by streaming it into an app-private, no-backup job directory while hashing. Reject changing or invalid input. Keep the original read-only. For the first milestone check the known English and German hashes in `win98_isos.json` and validate the El Torito image and boot files. Show a clear unsupported-media message for other images. Reuse the profile validation from [win98_iso.py](../../tools/win98_iso.py) before accepting compatible layouts. Never trust a file extension alone.
3. Check capacity on the actual private and shared paths. Budget the ISO copy, sparse 2 GiB raw disk, floppy, CAB scratch space, converted tree, staging copy and free-space reserve. Count simultaneous allocations on the same underlying storage together. Recheck before expanding and publishing. Detect full storage mid-write. Stream in bounded chunks and use 64-bit file offsets.
4. Generate `WIZARD.EXE` on the build host with [build_setup_helper.py](../../tools/build_setup_helper.py) and LLVM. Wire generated assets into Gradle, including clean builds. Preserve the Pentium II target. Keep the executable as guest data. Ship no Windows binaries, keys, Windows boot images, user disks or prepared machines.
5. Match `prepare_disk`, `prepare_floppy`, `answer_file` and `stage_finish`. Use a 512-byte-sector disk, active FAT32 type 0x0C at LBA 2048, the ISO's boot floppy, `SYS.COM` from EBD.CAB and the DOS startup scripts. Preserve DOS line endings, locale, keyboard and localized executable name. Put MSBATCH.INF on the private floppy and the helper and FINISH.BAT under guest `C:\NEO98`. Exercise the same generated templates in host tests. Compare the partition, FAT boot fields, file inventory and guest boot against the desktop version.

### 3. Run and observe Windows Setup

- Mirror `qemu_args` and `_run_setup` from the merged tree. Use PC, TCG, Pentium II, 128 MiB, one CPU, Cirrus VGA, no NIC, no visible display, raw IDE disk and read-only IDE CD. Attach the floppy only on the first boot. Use `-no-reboot` and a fresh VM worker on each expected reset. Keep the same disk. Start with the desktop limits of eight boots, 180 seconds to DOS, 600 seconds to Setup and two hours total. Measure actual phone timings.
- Parse complete COM1 lines for the current job and boot, including partial reads and final buffered output. Show phase names, elapsed time and bytes written. Keep the last confirmed step across reboots. Track DOS, CD, SYS, Setup start, helper start, name, license, key, wizard finish and optional clock. The helper can start twice. The clock may never appear. Treat `NEO98_KEY_REJECTED` as a fresh-key retry. Fail cleanly on `*_FAIL`, `NEO98_SETUP_RETURNED`, unexpected exit or timeout.
- Treat wizard completion as an intermediate step. Require `NEO98_SETUP_COMPLETE`, allow shutdown and disk flush, then run the equivalent of `validate_disk` for `NEO98.DONE`, both registry hives, Explorer and Kernel32. A preview is optional and must never drive clicks. Keep frames private and transient. No OCR, simulated typing or additional CD.
- Persist only non-secret job state and identifiers. Handle rotation, Home, screen lock, activity recreation and process death. Prevent duplicate starts. On cancellation stop the VM, wait for disk closure, remove only owned work and show the source choice again. After interruption restart from fresh media unless a validated completed disk allows conversion to resume. Never publish an uncertain disk.

### 4. Convert, validate and publish once

1. Use [win98_folder.py](../../tools/win98_folder.py) to read the partition at byte 1,048,576. Preserve long names, short aliases, FAT attributes, hidden `.neo98-index` files and `.neo98-volume`. Reject truncated chains, escaping names and collisions. Exclude the setup directory, completion marker and answer files. Convert on private storage first so FAT metadata and read-only flags do not depend on shared storage supporting POSIX permissions.
2. Keep the desktop order of first-boot cleanup, registry journal creation, time zone, Glide and copying the CD cabinets. Run `win98_c.write_checksums` and write `.neo98-setup.json` last. Do not run desktop development generators. Use the eventual published location for any recorded journal path. Check for temporary startup entries and leftover key-bearing answer files. Windows can retain registration data in its own registry. Warn that the live machine is visible to other apps with broad storage access.
3. Extract a shared Java publisher from `MacMachine.install`. Preserve the ZIP-specific archive checks in that route. Both sources should populate a new unique sibling on the destination volume, validate C and its matching C.registry, prepare D and move into an absent destination. Verify the ISO copy against its checksums and journal before publication. Keep the ZIP path compatible with older machines without modern checksums. Copy directly into staging without a temporary ZIP.
4. Serialize both sources with an app-private job lock. Respect the runtime's existing machine lock. Reject symlinks, duplicate names and case collisions during copy. Check permissions and recheck the destination at publication. Never replace or merge an existing folder. Test a competing folder appearing during import. A failed operation may delete only its own staging directory. Never delete or modify the source ZIP or ISO.
5. After publication, use the existing synchronized settings writer for `launch=desktop` and `machine.path`, then `MachineActivity`. If settings fail, recover via **Use this installation**. Preserve prior selectors on cancellation. Confirm re-opening uses the published machine without starting QEMU. Remove all temporary disks, staged media, previews and private setup data, including after a failed key.

### 5. Finish compatibility and regression testing

| Route | Pass condition |
| --- | --- |
| Fresh install | Complete English and German installations on the AVD and S24 without assistance after confirmation. Record the Finish transition, subsequent boot, completion signal, validation, Explorer, Notepad, save to C and D, shutdown and cold relaunch. Check German text and locale. Test at least one invalid key, then a successful retry. |
| ZIP and existing machine | Cover nested Finder ZIP, hidden indexes, missing or supplied D, legacy layout, duplicate roots, traversal, corrupt CRC, truncated registry and insufficient room. Preserve the existing shared machine, legacy private installation and direct-launch selector. Test denial and revocation of [storage access](https://developer.android.com/training/data-storage/manage-all-files). |
| Failure recovery | Cancel during media copy, VM boot, wizard and publication. Interrupt the installer process before and after the move. Simulate a missing helper, stale serial data, VM crash, no clock, lost permission, low storage and concurrent launches. Check cleanup, safe retry and absence of secrets in logcat, reports, notifications and saved state. |
| Wider ISO support | Port [win98_boot.py](../../tools/win98_boot.py) for the nonbootable fallback, including its extra SYS transfer reboot. Add Spanish `INSTALAR.EXE` and test with actual media before claiming parity. If adding ISO-in-ZIP or 7z, reuse the bounded single-image rules in [win98_source.py](../../tools/win98_source.py) under the ISO choice. |
| Release | Record APK growth, launch cost, install time, peak storage, memory and thermal behavior. Test ARM64 API 36 and the S24. Track a 16 KiB environment separately. Recheck Android controller, networking and graphics smoke tests plus desktop setup tests. Audit packaged assets and licenses. No proprietary fixtures or device identifiers in Git or hosted CI. |

## Device handoff

On 2026-12-29 wireless ADB connected to the Galaxy S24 Ultra (SM-S928B, Android 17 API 37, arm64-v8a, 4 KiB pages). Both storage views reported about 617 GiB free. ADB shell preserved a test journal, nested hidden indexes, volume metadata and a Unicode filename through a sibling directory move. ASCII case aliases were observed. The probe cleaned up its temporary directory. Repeat inside the APK with its own storage permissions.

**Protect the existing app.** The installed package `org.neo98.android` had a running process and a private `files/machine` with C and C.registry, plus `files/launch`. There was no private `machine.path` or public `Documents/Neo98`. Use the separate test package and destination from step 0. Check again before each run. The existing `smoke.py`, staging and launch tools target the original package. Parameterize them before use on this phone. Never clear, reinstall over, force-stop or change the launch selector of the owner's package during these tests.

The ignored build/android folder contains Platform Tools, sdk-local with platform 36, Build Tools 36, NDK r29 and CMake, Temurin JDK 17 and Gradle. See the [probe commands](../../platform/android/setup-probe/README.md) for the environment. The full runtime also needs the host shader compiler and dependencies.py. Both the regular and isolated debug APKs build after the merge.

The merged baseline passed 38 setup, 37 ISO and 5 time zone tests, plus the native Android network, pointer and desktop scale probes on macOS. The Android package checks also passed. Use the private English and German ISOs in the owner's local `~/tmp` for the real-media runs. Prompt for the key at test time. Keep real media, credentials, generated disks and raw device logs outside version control.

```sh
export PATH="$PWD/build/android/platform-tools:$PATH"
adb devices -l
adb mdns services
# Choose the S24 entry from the current list.
export ANDROID_SERIAL='<current S24 transport>'
adb -s "$ANDROID_SERIAL" shell 'getprop ro.product.model; getprop ro.build.version.sdk; getconf PAGE_SIZE; df -h /data /sdcard'
```

If disconnected, use the current IP and port on the main Wireless debugging screen with `adb connect IP:PORT`. If the trust record has expired, open **Pair device with pairing code**, run `adb pair IP:PAIRING_PORT` and type the displayed code at the prompt. Confirm `device` in `adb devices -l`. [Android wireless ADB instructions](https://developer.android.com/tools/adb) cover both steps. Keep codes and keys out of commands and documentation.

## Deliverables for Sol

Work in reviewable commits. First report the dual-media test and disk conversion comparison with commands, measurements and blockers. Then implement the shared publisher and dual-source UI, on-device preparation and VM loop, conversion and recovery, and finally the compatibility matrix. Keep [the tracker](../execution/TRACKER.md) current with per-device results, [issues](../issues/ISSUES.md) with reproducible failures and [the handoff](../handoffs/CURRENT.md) with the next command. Require a working desktop on the phone for sign-off.
