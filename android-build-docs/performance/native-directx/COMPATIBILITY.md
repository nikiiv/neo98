# SDK compatibility audit · d367c4a

Source coverage, not parity certification. References below are relative
to sdk/dx/ddraw unless qualified. There is real legacy code beyond the
older comment in sdk/dx/d3d.itf. No evidence that it is interchangeable
with every installed Microsoft runtime.

| Area | Coverage and limits | Implications for x86 |
| --- | --- | --- |
| DirectDraw 1, 2, 4, 7 | ddraw_main.c exports, ddraw_object.c versioned faces, explicit QI and refcounts, mode enumeration and exclusive window hooks. SetDeviceWindow/CreateDeviceWindow flags refused. | Preserve controlling IUnknown, COM identity and window proc chaining. |
| Surface 1, 2, 3, 4, 7 | ddraw_surface.c attachments, palette, clipper, gamma, system vs driver backing, lifetime. Different source and destination formats can be refused, BltBatch unsupported. | Distinct Win32 descriptor sizes, nested pointers, pitch and DC lifetime. |
| Lock/Unlock, Blt, Flip, GetDC | System surfaces use process memory and ddblit.h. Driver surfaces call NEO98DX. Driver owns scanout, leases and DC views. | Never return host pointers. Retain guest-visible writes before unlock, pixel reads and screenshots. Test lock flags and aliased surfaces. |
| Loss and recovery | ExclusiveWindowProcedure, lost driver surfaces, Restore and RestoreAllSurfaces. | Foreground, mode switch and callback reentry need live cross-ISA tests. |
| D3D 1/2/3 and devices | d3d_legacy.c, tables, caps and VB include files implement interfaces, handles, views, material, execute buffers and legacy draws. ViewLightElements, ExecuteValidate and ExecuteOptimize return E_NOTIMPL, statistics limited. | Preserve version-specific errors. Defer legacy support until tested as a family. |
| D3D 7, Device7 | d3d_main.c registers interfaces and enumerates HAL/T&L via D3dCaps. d3d_device.c handles creation, refs, scenes, packed, indexed, strided and VB draws. ValidateDevice assumes one pass and PreLoad validates only. | No general RGB software replacement established. Preserve caps and callback stop/error behavior. |
| Textures, depth, render state | Driver-backed textures, mip chains, Load, stage state, render states, Z attachments, viewport, state blocks, clip planes and material changes. | Check format enumeration, texture identity, blending, depth, GetDC and restoration together. |
| Lights, transforms, buffers | d3d_vertex.c handles FVF, ProcessVertices and visibility. Device Submit can compute software colors for excess lights. Other geometry goes through the backend. Vertex buffer lock and process live in d3d_main.c. | Layout, strided pointers and writable result buffers require checked conversion. |
| Threading and errors | DllMain creates the guest critical section. Many methods validate arguments, take locks, call other DLLs and return HRESULTs. | Host locks cannot be held across arbitrary guest callbacks. Test null, invalid and stale handles, reentry and refcount paths. |

tools/arm64_d3d_fixture.c covers surface reads, textures, depth and draws.
tools/arm64_ddraw_fixture.c tests methods and bytes. tools/test_arm64_dx_native.cpp
is an ARM64 guest runner, not an Android backend comparison. Its named Python
wrapper is absent here. tools/test_d3d_demo_guest.py separately covers HAL
and T&L, state blocks, gamma, windowed output and pacing. The current
tools/test_arm64_dx_headers.py generated 2,886 probes then SKIPPED the
mingw-w64 comparison because that compiler is unavailable. No SDK parity
or ARM64 guest performance claim follows from source review.
## EXP-016 · compiler and fixture evidence

Clang Windows targets, generated SDK headers and isolated PE32 adaptation.
All sizes and offsets in bytes. See [control and limits](CONTROL.md).

| Object | ARM64 | x86 |
| --- | ---: | ---: |
| DdFace | 24 | 12 |
| DDSURFACEDESC2 | 136 | 124 |
| lpSurface offset | 40 | 36 |
| D3DDRAWPRIMITIVESTRIDEDDATA | 192 | 96 |
| Device7 or Surface7 vtable | 392 | 196 |
| DrawPrimitive or Lock offset | 200 | 100 |
| NEO98D3D_DRAW | 28 | 28 |
| NEO98D3D_CAPS | 1484 | 1484 |
| NEO98DX_PLANE | 48 | 48 |

An x86 guest DLL can produce the same flat driver records. Public
structures and method slots still require native-width declarations.
DIB leases worked on the two FEX targets for this fixture. HostPointer
checks in tools/host_fex_cpu.cpp reject device apertures, unmapped spans
and side pages. Passing one demo does not validate these failure paths.
No claim of support for other SDK exports, registration, callbacks,
lifetime edge cases or lost-device recovery.
