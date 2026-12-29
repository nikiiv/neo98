# Performance issues

## PISSUE-001 · IN PROGRESS · High

Reproduce with a measured flight and compare displayed, frames and actual
present stamps. Acceptance needs distinct displayed guest images. Prior
reports count successful Android posts and actual layer presentations even
when they repeat content. Presenter::Publish replaces pending images and
the worker posts without a guest sequence. Correlate guest identity to
actual display before claiming unique FPS. Close with a dropped/repeated
frame test and device verification.

## PISSUE-002 · IN PROGRESS · Medium

On c03de55 repeat the same Instant Action inputs. B1280-2a recorded
816 draws/frame versus 562 in B1280-1. AI, starting orientation and
encounters vary. Blind before/after FPS is confounded. Match input,
HUD state, thermal range and work per frame. Use a deterministic Vulkan
fixture to isolate rendering and keep the game as the acceptance gate.

## PISSUE-003 · PASSED · Medium

B1024-d mixed title and combat. Reproduce by trying to restart with a cursor
offset from another screen size, then waiting through timeout. Expected a
second flight. Actual log ended in 640×480 menu with a gap in layer output.
Discarded. Capture now refuses mixed modes, lost focus, late input, short
telemetry and nonoverlapping timestamp buffers. B1024-f accepted and
B1024-d rejected by combat_summary.py. Check cockpit shots, especially 640.

## PISSUE-004 · PASSED · Low

Offline assembleRelease failed in lintVitalAnalyzeRelease with the missing
31.10.1 lint-gradle dependency. Retried with network on the existing cache.
See release-original.log and release-online.log under the private evidence
root. Full assembleRelease passed including lint, unsigned output preserved.

## PISSUE-005 · Low · PASSED

Starting the first native test binary on the AVD failed to load
libc++_shared.so. The APK runtime is statically linked. Use the same
NDK driver with -static-libstdc++ on the probe. Three 24-case runs on
each target completed with Vulkan and real synchronous readback (EXP-003).
