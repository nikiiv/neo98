# Neo98 settings on Android

Touch the Windows screen with **three fingers**, press **Android Back**
or **Ctrl+Alt+M**, or hold **View + Menu** on an Xbox controller for
half a second. Windows and its audio pause while the menu is open.
Each visit starts on **Machine → Operations**.

| Tab | Pages |
|---|---|
| [Machine](#machine) | [Operations](#operations) · [Input](#input) · [Drives](#drives) · [View](#view) |
| [Gaming](#gaming) | [Gamepad](#gamepad) · [DOS](#dos) |
| [Network](#network) | Internet, LAN and Wi-Fi |
| [System](#system) | [Video](#video) · [CPU](#cpu) |
| [Save states](#save-states) | Ten slots, available only in the private save-state build |

## Navigation

Tap or click a tab, page or command directly. The active tab and page
look pressed in and have bold labels. Other buttons look raised.
The dotted white border on a navy row shows what **A** or **Enter**
will activate. The hints at the bottom change as you move.

| Action | Controller | Keyboard |
|---|---|---|
| Previous or next tab | LB or RB | Ctrl+Shift+Tab or Ctrl+Tab |
| Previous or next page | D-pad left or right | Left or right |
| Move between controls | D-pad up or down | Up or down |
| Select, toggle or apply | A | Enter or Space |
| Cancel an edit, go back or close | B | Esc |

Tabs and pages wrap. Returning to a page restores the focused control while
the menu stays open. Hold up or down to scroll. Movement skips disabled
controls and stops at the ends. **Close**, **×** and Android Back go back
or dismiss the menu. Restart and overwrite prompts start on **Cancel**.

## Machine

### Operations

| Control | What happens |
|---|---|
| Restart… | Starts a new Windows desktop session after confirmation. Save your work first. |
| Restart in safe mode… | Restarts in safe mode once. The next normal start uses your usual settings. |
| Write crash report | Saves a screenshot, JSON and Markdown locally. The menu shows the path, normally under `Documents/Neo98/Reports`. |
| Pause / Resume | Keeps Windows paused after you close the menu. Tap **Paused · Tap to resume** or reopen the menu and choose **Resume**. |
| Pause when Neo98 loses focus | On by default. Turn it off to keep Windows running while visible behind another window. Home and screen lock still pause Windows. |
| Power → Shut down Windows… | Opens the Windows shutdown dialog. Confirm the choice inside Windows. |

### Input

| Control | What happens |
|---|---|
| Open menu with Ctrl+Alt+M | On by default. Turn it off to let a Windows program use the shortcut. The other ways to open the menu still work. |
| Release mouse | Available when a game captures the pointer. Click inside the game to capture it again. |
| Send Ctrl+Alt+Delete | Opens the Windows **Close Program** dialog. |
| Send Alt+F4 | Asks the active Windows application to close. Use this if Android intercepts the keyboard shortcut. |

### Drives

Close files and DOS programs before switching drives. The menu shows
the current location and access mode. Ordinary installations remember
mounts after a restart. Private save-state sessions start with internal
D: and an empty E: each time.

- **CD-ROM E:** Choose **Mount image or folder…**. Select an ISO or a CUE
  sheet with its accompanying data files, or open a folder and choose
  **Use this folder as CD-ROM**. E: is always read-only. **Eject CD-ROM**
  leaves it empty. Use **Locate CD-ROM…** if the saved location is missing.
- **Drive D:** Starts at **Internal D:**, normally `Documents/Neo98/D`.
  Select **Choose folder…**, browse to a folder, then select **Use this
  folder as D:**. **Writes change the original files.** Check **Read-only**
  before mounting to prevent writes. **Return to Internal D:** restores the
  original folder. If a location goes missing, Neo98 uses Internal D:
  until you choose **Locate folder…** or clear the saved selection.

The browser lists internal storage and accessible removable volumes.
Use **↑ Up** to return to the parent folder or **Cancel** to leave the picker.

### View

**Coming soon**. Current display settings are under [System → Video](#video).

## Gaming

### Gamepad

Pair the controller in Android first. The menu shows the connected
controller or a connection prompt. Neo98 remembers the controller and
its settings across launches. Changes apply immediately. Reopen
games that check for controllers only at startup.

| Control | How to use it |
|---|---|
| Select controller… | Pick one paired controller. Neo98 remembers it when it reconnects. **Back** keeps the current choice. |
| Show controller in Windows | Off by default. Enable to expose one controller in Windows. Menu navigation and input testing work either way. |
| Gamepad → Switch to Flight Stick / Flight Stick → Switch to Gamepad | Gamepad is the default. In Flight Stick, the left stick rolls and pitches. The right stick controls rudder and throttle. Release it to hold speed. |
| Also use LT and RT as buttons 11 and 12 | Keeps both analog axes and adds button presses. Defaults to off for Gamepad and on for Flight Stick. Each profile remembers its choice. |
| Use D-pad as buttons … instead of the POV hat | Flight Stick only, off by default. Up, right, down and left become buttons 13–16 with trigger buttons enabled or 11–14 without them. Diagonals press two buttons. |
| Test input… | Shows axes, buttons and the hat without changing the saved flight throttle. Press B or tap **Back to settings (B)** to return. |
| Left dead zone / Right dead zone | Each starts at 12% and accepts 0–40%. Raise the value if a centered stick drifts. |
| Trigger threshold | Starts at 50% and accepts 10–100%. Trigger buttons release ten percentage points below the press threshold. |

To edit a slider, press **A**, adjust with **left/right**, then press
**A** to apply or **B** to cancel. Dragging applies the value immediately.
See the [Windows axis and button map](../../platform/android/README.md#gamepad-menu).

### DOS

**Coming soon**. This page has no settings yet.

## Network

Changes take effect immediately and are saved on Android. The adapter line shows the IPv4 address
or connection status. Windows uses a virtual Ethernet adapter even when
Android connects over Wi-Fi.

| Control | What happens |
|---|---|
| Internet connected | On by default. Turn it off to disconnect the virtual cable. Local sockets remain available. |
| Allow LAN connections | Off by default. Enable before starting a Windows server to allow incoming connections from other devices. Restart servers that already opened a port. |
| Wi-Fi in Windows | Off by default. Shows nearby networks and connection details in the Windows tray. Scanning needs Android Location turned on and precise location permission. Internet access works without scans. |
| Android Wi-Fi settings… | Opens Android's network picker. Join networks and enter passwords there. |

See [Wi-Fi permissions and tray troubleshooting](../../platform/android/README.md#network-menu).

## System

**Show FPS counter** changes immediately. Other choices apply at the next
Windows start or state load. **Restart Windows to apply…** appears on both
pages while changes are pending. Save work before confirming, or close
the menu and restart later. A saved state restores its own display mode.
Restart at the desktop to check a resolution change.

### Video

Under **Display**, both switches start off on a normal installation.

| Control | What happens |
|---|---|
| Use 1280 × 1024 | Starts the desktop at 1280 × 1024. Clear to use the Windows resolution. Games can still switch modes. Safe mode skips this override. |
| Show FPS counter | Shows Android window posts (FPS) and DirectDraw updates (DX). Repeated pictures can count toward FPS. See [counter details](../../platform/android/README.md#on-screen-fps-counter). |

The **Vulkan** and **Frame output** switches below start on. Leave them
enabled for normal use. To investigate a problem, change one setting at a
time. Turning off a parent disables its dependent options while retaining
their saved choices.

| Vulkan | What it does |
|---|---|
| Persistent Vulkan pipeline cache | Reuses graphics pipelines between launches to reduce first-use stutter. Turning it off skips reading and writing the cache and keeps the existing file. Android may reclaim that space. |
| Batch compatible draws | Combines compatible drawing commands. Required for strip joining and fan grouping. |
| Join triangle strips | Joins compatible solid shapes when batching is on. |
| Group non-overlapping triangle fans | Groups safely separated shapes when batching is on. |
| Keep fan groups across texture changes | Keeps a group together when the texture changes. Requires fan grouping. |
| Skip redundant Vulkan bindings | Reuses unchanged graphics settings between draws. |
| Reuse descriptor lookup storage | Reuses memory for looking up textures and shader inputs. |
| Copy only referenced vertices | Copies only the parts of a vertex list needed for drawing. |
| Skip surface uploads before full clears | Avoids copying pixels that a full clear will overwrite. |

| Frame output | What it does |
|---|---|
| Accelerate 16-bit color conversion | Speeds up conversion of supported 16-bit pictures. |
| Retain full color during conversion | Keeps the full-color picture in the same pass. Turning it off uses separate copies at the same precision. |
| Accelerate game scaling | Speeds up enlargement of supported fullscreen pictures. |
| Align display updates with DirectDraw | Adjusts when Neo98 checks for new frames in fullscreen games. |

### CPU

| Group | Control | What it does |
|---|---|---|
| FEX translation | Share FEX block exits | On by default. Reduces repeated code when Windows programs return control to Neo98. |
| FEX translation | Use shorter FEX blocks | Off by default. Can reduce the time spent translating code but slow some programs. |
| Scheduling | Limit idle sleep to guest deadlines | On by default. Wakes Windows in time for upcoming work while idle. |

## Save states

This tab appears only in the private save-state build. A state captures
the running session, including memory, private C: and D: drives and the
registry. Older quick saves appear newest first. **Clearing app data
deletes the private snapshots.** Changes to
external folders survive a restore.

1. If prompted, choose **Return to Internal D:** and **Eject CD-ROM**.
   Wait for Windows to be running and exit any DOS session.
2. Choose one of ten rows. **Timestamp** shows local capture time,
   **Empty** or **Unavailable**. Use up/down to move between slots and
   left/right to switch between **Save** and **Load**. The Load column
   skips empty and unavailable entries.
3. **Save N** captures the session. For an occupied slot, choose
   **Replace** or **Cancel**. **Load N** backs up the current session
   and restarts Neo98 into the selected state.

[Android documentation](../README.md) · [Technical reference](TECHNICAL.md)
