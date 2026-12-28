# Development plan

Keep one source tree for macOS, Linux and Android. The sibling worktree isolates development. Shared code stays in the existing runtime and renderer. Limit platform-specific code to host services and build integration. See the [research notes](../research/FEASIBILITY.md) for source paths and candidate workloads.

| Stage | Dependency | Exit test |
| --- | --- | --- |
| 0. Emulator | Apple Silicon | Boot Android 16, verify API 36, ARM64, page size and graphics, save evidence |
| 1. Build | 0 | Build a debug arm64-v8a APK, start a native activity and recreate its surface. Verify macOS and Linux entry points still build on their own hosts |
| 2. CPU | 1 | Run patched FEXCore probes in the app, log translated blocks and verify page permissions and invalidation |
| 3. Display | 1 | Compare offscreen Vulkan output with a reference, then present through an Android surface across resume |
| 4. Launch | 2, 3 | Stage one private copy of C and C.registry. Direct-launch a known Win32 program, open it again through the desktop, check keyboard input, touch pointer mapping and persisted state after restart |
| 5. DirectX | 4 | Run DirectDraw, DEMO3D and an external D3D guest. Save frame comparisons, translation evidence and timing |
| 6. Glide | 5 | Run the Glide 2 grid and external clear/swap test with the Vulkan renderer |
| 7. DOS | 6 | Check DOSBox Pure video modes, key events, file output, shutdown and second launch |
| 8. StarLancer | 7 | Pass the Instant Action protocol below |

Run the suite first on Apple Silicon, repeat with the Linux-built APK on the Mac emulator, then on physical ARM64 hardware. Use identical input data and report each environment separately. No commercial content belongs in build artifacts or hosted CI.

## Instant Action protocol

1. Launch the installed Lancer.exe and navigate to Instant Action with touch emulating a mouse. Record any missing media prompt separately.
2. Allow the intro to finish. Record its duration separately and start the timer at controllable flight.
3. Fight for five continuous minutes using keyboard steering and firing. A death before five minutes requires another attempt. Record frame times, stalls, graphics defects, input loss and crashes. There is no FPS threshold yet.
4. Return to the menu, exit and relaunch. Save logs and a result summary. A menu screenshot alone cannot pass.

### Timing clarification · 2026-12-27

Instant Action has a countdown. Destroying fighters extends the round. The
owner confirmed that extending it through kills is outside the port test.
Keep the five-minute continuous steering and firing measurement on the AVD.
On hardware report actual duration, normal timeout, death, guest fault or
manual exit separately. Keep the 300-second hardware result open if a
full round ends sooner. Measure intro time per device from selection to
control and exclude it from the combat interval.
## Android Machine overlay

The owner selected the Windows desktop workflow. Implement Machine first,
with placeholder DOS, Network and View tabs. Use the existing guest
providers for an always-present internal D, alternate folder D and optical
E. Verify session restart, manual pause, guest keys, media and input on
API 36. See [ADR 12](../research/ADAPTERS.md#adr-12--android-machine-controls-and-guest-lifetime).
Microphone, serial, additional machines, saved states and display options
are **DEFERRED**.
