# Android settings implementation

Use the [user guide](USER.md) for labels, defaults and operating instructions.
This map follows the same menu order. Android stores preferences in
`controls`. [MachineActivity.configuration](../../platform/android/src/main/java/org/neo98/android/MachineActivity.java#L67)
supplies launch settings to [Controls::Bind](../../platform/android/machine_controls.h#L115).
Live actions pass through [Controls::Queue](../../platform/android/machine_controls.h#L48)
to [Guest::Command](../../platform/android/guest.cpp#L838). The panel handles
replies in [update](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L726).

## Navigation

[MachinePanel](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L35)
defines tab order, [page names](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L149)
and [page dispatch](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L319).
[tabFace](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L243)
draws raised inactive and pressed active buttons. [navigate](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L841)
keeps the dotted command focus separate, remembers each page's row and
handles modal controls. [Gamepad.handle](../../platform/android/src/main/java/org/neo98/android/Gamepad.java#L306)
maps buttons and HAT axes. [Guest input](../../platform/android/guest.cpp#L536)
and the [controller chord](../../platform/android/src/main/java/org/neo98/android/Gamepad.java#L212)
open the same panel.

## Machine

### Operations

[operations](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L644)
groups restart, safe mode, reports, manual pause, focus policy and shutdown.
[confirm](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L704)
sends the one-boot mode. [WriteReport](../../platform/android/guest.cpp#L793)
writes locally. The [guest loop](../../platform/android/guest.cpp#L1236)
combines visibility, focus and pause state. [MenuKey](../../platform/android/guest.cpp#L913)
requests shutdown through the Windows shell or falls back to Windows security.

### Input

[input](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L654)
saves the [Ctrl+Alt+M shortcut](../../platform/android/guest.cpp#L624),
enables release only for a [captured mouse](../../platform/android/guest.cpp#L699)
and queues [Ctrl+Alt+Delete and Alt+F4](../../platform/android/guest.cpp#L913)
for delivery after the menu closes.

### Drives

[drives](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L661)
opens [MediaPicker](../../platform/android/src/main/java/org/neo98/android/MediaPicker.java#L25)
for D: folders, read-only selection and E: folders or images.
[Media::Swap](../../platform/android/machine_media.h#L25) handles mounts,
return to Internal D: and eject. Successful replies update saved paths
or, for [private sessions](../../platform/android/guest.cpp#L991), temporary mounts.

### View

[Machine page dispatch](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L354)
renders **Coming soon**. Display controls live in [Video](#video).

## Gaming

### Gamepad

[gamepad](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L479)
builds the device picker, Windows exposure, profile, trigger buttons,
Flight Stick hat buttons, input preview and [sliders](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L427).
[Gamepad](../../platform/android/src/main/java/org/neo98/android/Gamepad.java#L35)
persists the selected device and tuning. [GamepadState.map](../../platform/android/src/main/java/org/neo98/android/GamepadState.java#L65)
applies dead zones, threshold and profile mapping before [native publication](../../platform/android/machine_controls.h#L93).
[Test input](../../platform/android/src/main/java/org/neo98/android/Gamepad.java#L155)
uses separate preview state.

### DOS

[Gaming page dispatch](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L364)
renders **Coming soon**. The tab has no DOS configuration switches.

## Network

[network](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L558)
exposes Internet, LAN, Wi-Fi visibility, Android Wi-Fi settings and
[adapter status](../../platform/android/guest.cpp#L815). [Live network commands](../../platform/android/guest.cpp#L865)
change the virtual link and new listener bindings independently of
[WirelessNetworks](../../platform/android/src/main/java/org/neo98/android/WirelessNetworks.java#L63),
which manages scan permissions, results and Android's connection picker.

## System

[systemSettings](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L189)
lays out 18 switches. [SystemOption](../../platform/android/src/main/java/org/neo98/android/SystemOption.java#L8)
defines 17 launch choices, their preference keys, dependencies and defaults.
[refreshOptions](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L175)
compares effective choices with the running configuration to show
**Restart Windows to apply…**. [SystemOptions::Read](../../platform/android/system_options.h#L16)
decodes them at startup. The FPS counter also has a live command.

### Video

| Group | Controls and implementation |
|---|---|
| Display | [Use 1280 × 1024](../../platform/android/system_options.h#L40) · [Show FPS counter](../../platform/android/guest.cpp#L878) · [Overlay drawing](../../platform/android/frame_overlay.h) |
| Vulkan | [Persistent Vulkan pipeline cache](../../platform/android/guest.cpp#L1067) · [Batch compatible draws and join triangle strips](../../tools/host_vulkan.cpp#L2383) · [Group non-overlapping triangle fans and keep fan groups across texture changes](../../tools/host_vulkan.cpp#L2461) |
| Vulkan | [Skip redundant Vulkan bindings](../../tools/host_vulkan.cpp#L308) · [Reuse descriptor lookup storage](../../tools/host_vulkan.cpp#L1364) · [Copy only referenced vertices](../../tools/host_vulkan.cpp#L1476) · [Skip surface uploads before full clears](../../tools/host_vulkan.cpp#L1859) |
| Frame output | [Accelerate 16-bit color conversion and retain full color during conversion](../../tools/host_vulkan.cpp#L618) · [Accelerate game scaling](../../platform/android/guest.cpp#L1547) · [Align display updates with DirectDraw](../../platform/android/system_options.h#L57) |

### CPU

**FEX translation** configures [Share FEX block exits and Use shorter FEX blocks](../../platform/android/guest.cpp#L1059).
Short blocks cap translations at 64 instructions. The [ordinary FEX cap](../../tools/host_fex_cpu.cpp#L179)
is 300. **Scheduling** uses [Limit idle sleep to guest deadlines](../../platform/android/system_options.h#L47)
in the [guest loop](../../platform/android/guest.cpp#L1435).

## Save states

The private build [publishes slot metadata](../../platform/android/guest.cpp#L995)
to reveal [saveStates](../../platform/android/src/main/java/org/neo98/android/MachinePanel.java#L612).
[StateSlots](../../platform/android/state_slots.h#L11) assigns ten rows and
encodes empty, usable and unavailable timestamps. The panel confirms
replacement. The [guest worker](../../platform/android/guest.cpp#L1388)
checks media and session readiness, saves the selected slot or backs
up the session before a load.

## Verification

Run the [synthetic menu test](../execution/SMOKE.md#synthetic-menu-test)
for [tab appearance and navigation](../../platform/android/panel-test/src/main/java/org/neo98/android/PanelTest.java#L171)
and command delivery. The [host suite](../../platform/android/synthetic.py)
checks native settings independently. Follow the [documentation rule](../README.md#settings)
when changing the menu.
