# Decision record · DirectX boundary

d367c4a, PERF-010. Keep x86 programs on Microsoft DirectX. Test a
small change to shared command handling first. No automatic selection,
loader bypass, mixed COM identities, binary patch or installation change.

## Existing split

ARCHITECTURE.md, docs/ARM64-APPS.md and docs/DIRECTX-VERSIONS.md explain
which Windows code is installed and which is provided. src/x86_modules.cpp
checks Arm64Process before FindArm64SystemModule and rejects conflicting
PE machine types. tools/arm64_dx.py builds ARM64 PE DLLs embedded through
tools/host_arm64_modules.cpp. src/dll_routes.h separately routes DDRAW16
and NEO98DX. This is intentional. The original D3DIM700 builds a DP2
stream consumed by src/x86_ddhal.cpp. The SDK's d3d_device.c has its own
pool and Flush calls D3dDrvRun. Both terminate in Gpu::Backend, sharing
direct3d_state.h and win98_ddhal.h, not device or surface identities.

The SDK's 70-neo98dx.api and neo98dx_abi.h carry flat 32-bit fields.
That does not make the SDK's public pointers, objects or callbacks Win32.
src/x86_dx_driver.cpp uses DIB leases instead of the original video heap.
src/x86_dx_d3d.cpp checks ranges and requests cpu->HostPointer. FEX reserves
a window, handles page permissions and may keep pages separately. A device
aperture, noncontiguous mapping or a different engine can refuse a pointer.
Validate each input and output, handle wraparound, copy inaccessible views
through checked guest memory or reject, and pin or copy deferred inputs.
Never cache a raw pointer across guest reentry or expose a host address.
Apple Hypervisor runs the ARM64 application. It is not required by the
state definitions, driver command format or shared Vulkan/Metal backend.

## Alternatives

| Choice | Potential saving and crossings | Effort, compatibility and maintenance | Reuse, portability and test |
| --- | --- | --- | --- |
| A · Native COM adapter | At most the translated runtime component before dispatch, conversion and native work. Per-call gates could swamp it. | Very high. Must marshal identities, lifetime, structs, callbacks, synchronization and device loss. | Generate slots and signatures from .itf, hand-specify pointer directions and lifetimes. Share logic across ARM hosts. Differential COM tests first. |
| B · x86 proxy | Still runs proxy and batching via FEX. Flat packets keep crossings low only if state reads, failures and getters flush correctly. | High. Two cooperating ABIs, guest stubs, validation and ordering. | Reuse SDK batch format, host driver and guest dispatch. Compare identical packet and error traces across hosts. |
| C · Selective HAL | Can reduce copying and preparation outside translated time. No extra gates. | Small, local risk to ranges and ordering. | Shared x86 HAL, both renderers. Test deterministic vertex streams, guest screenshots, locks and CPU time. Preferred experiment. |
| D · Rebuild SDK for x86 | Controls for runtime complexity. Still translates, cannot measure native execution alone. | Medium to high. Need PE32 toolchain, import dispatch and DIB lease validation. | High SDK reuse. Compare to Microsoft in an isolated guest with identical driver caps. |
| E · Keep runtime | No translation savings or added crossings. Focus on presentation and synchronization. | Lowest compatibility risk. | All current paths retained. Default if C has no repeatable benefit. |

If another game justifies A/B/D, choose one runtime per process before
its first DirectDraw object escapes. Preflight backend and ABI support,
fall back to the installed runtime only before construction. Never swap
live objects. Compare same Vulkan driver on the same device, offscreen
format, geometry, texture changes, lock/readback and checksums. A Mac
Hypervisor/Metal result cannot stand in for native Android Vulkan.
## Decision after EXP-016

Retain C plus E. [Option D](CONTROL.md) crossed the existing flat driver
interface successfully in a private test. The T&L image comparison passed
in the tested region but yielded no guest FPS improvement. The HAL path
changed the work and image. No UI switch, automatic fallback logic or
option A/B prototype is justified by these samples. For other titles
measure model-space vertex submission and translation time first.
