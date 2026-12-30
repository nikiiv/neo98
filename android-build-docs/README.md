# Neo98 on Android

## Settings

- [User guide](settings/USER.md) covers every tab, control, shortcut and default.
- [Technical reference](settings/TECHNICAL.md) links each page to its implementation.

**Keep both guides current.** Every change to settings must update both
guides in the same change. Check names, order, navigation, defaults,
availability, dependencies, persistence and when changes take effect.
Verify source links after moving code and run the [synthetic menu
test](execution/SMOKE.md#synthetic-menu-test) for UI changes.

## Automated verification

[Host CI tests](performance/experiments/EXP-042.md) and the
[API 36 menu test](execution/SMOKE.md#synthetic-menu-test) use generated
inputs. Device and game reports below are historical reference material.

## Performance on Android

[Combat protocol, build audit and results](performance/README.md)

[Experimental Android machine states and S9 verification](performance/experiments/EXP-024.md)

**Status** · The Apple Silicon AVD passed Stages 0–8. The phone passed through Stage 7 and completed a timed Instant Action round. The five-minute run was on the AVD. Linux execution and desktop graphics comparisons are BLOCKED. See [build instructions](../platform/android/README.md) and [flight results](execution/TRACKER.md#stage-8).
The first target is Android 16 on ARM64. The original port uses a prepared installation for both direct launch and desktop launch. Android supports [Windows 98 SE ISO setup](planning/ON_DEVICE_SETUP.md) alongside the Mac ZIP importer. See [integration checks](execution/TRACKER.md#android-installer-and-performance-integration) for emulator coverage and limits.

A **direct launch** starts a specific program in a prepared installation.
A **desktop launch** opens the guest desktop so the user can choose a program.

## Gamepad

[Pair, select and test an Xbox controller](../platform/android/README.md#gamepad-menu)
covers the layouts and menu shortcut. See [controller and keyboard navigation](../platform/android/README.md#machine-menu), [ADR 14](research/ADAPTERS.md#adr-14--one-windows-controller-per-android-machine)
and [device evidence](execution/TRACKER.md#xbox-controller).

## Network

[Internet, LAN and Windows Wi-Fi](../platform/android/README.md#network-menu)
describe the switches and Android permissions. See [ADR 13](research/ADAPTERS.md#adr-13--ethernet-transport-and-windows-wireless-visibility)
and the [socket and tray tests](execution/TRACKER.md#android-network-menu).

## Machine menu

[Controls, keyboard and drives](../platform/android/README.md#machine-menu)
are under Machine → Operations, Input, Drives and View. Gaming groups Gamepad and DOS. See [ADR 12](research/ADAPTERS.md#adr-12--android-machine-controls-and-guest-lifetime)
and the [device runs](execution/TRACKER.md#android-machine-overlay).

## Verification order

1. Build on Apple Silicon. Run the first ARM64 Android 16 emulator tests on Apple Silicon.
2. Build on Linux and drive the Apple Silicon ARM64 emulator over ADB. Evaluate a GitHub runner or a user-supplied Linux box at this stage. Use an authenticated private connection and keep machine data on the Mac.
3. Repeat on a physical ARM64 Android 16 device before sign-off.

## Install from a Mac ZIP

See the [first-launch and file manager instructions](../platform/android/README.md#install-from-a-mac-zip).
The live C drive and journal are in **Internal storage → Documents → Neo98**.
[Tablet and emulator verification](execution/TRACKER.md#mac-zip-import-and-shared-storage)
and [shared storage decision](research/ADAPTERS.md#adr-11--mac-zip-import-and-a-file-manager-visible-machine).

## Local baseline

The source machine has `$HOME/Neo98/C` (about 1.5 GiB), its sibling `C.registry` journal, and `C/Program Files/Microsoft Games/StarLancer/Lancer.exe`. Take a consistent copy while the machine is closed, excluding host locks. Keep the original untouched and all machine data outside Git. Use separate writable copies for reproducible runs.

Read the [feasibility research](research/FEASIBILITY.md).

## Working documents

- [Development plan](planning/PLAN.md) covers dependencies and acceptance tests.
- [Execution tracker](execution/TRACKER.md) records work and evidence.
- [Issue tracker](issues/ISSUES.md) lists risks and closure criteria.
- [Handoff](handoffs/CURRENT.md) gives the next reproducible step.
- [Android port decisions](research/ADAPTERS.md) covers build and runtime boundaries.
