# PERF-010

* PASSED · Validate starting point d367c4a. EXP-012 retained, 013 reverted.
  The previous 52 FPS combat pilot predates the clear optimization.
* PASSED · EXP-014. PC14a on SM-X910 measured 188 DDRAW + D3DIM700
  samples out of 8,694 worker samples, about 0.284 ms per Flip.
  PC14b and PC14c confirmed the small contribution.
* PASSED · Audit ARM64 SDK, dynamic API and device trace.
* PASSED · [EXP-015](../experiments/EXP-015.md) selective HAL staging. Reduced DP2 cost on three S9 traces. No proven change to FPS.
* PASSED · EXP-014 attribution and SDK audit. Parent d367c4a, changed
  platform/android build switches, dx_probe.*, dx_summary.py, worker and
  CPU reporting, tools/host_fex_cpu.cpp and src/x86_modules.cpp plus
  src/x86_ddhal.cpp diagnostics. Compare PC14a/b/c with V12abc, V12g,
  DV12g and TC14a. [Before/after and risks](BENCHMARKS.md).
  The CPU estimate moved from unknown to 0.265 ms/frame. Instrumentation
  only. Three analyzer tests and two window tests pass. Emulator DEMO3D
  corroborates the method probe on both HALs. Desktop hosts unchanged.
* DEFERRED · EXP-014 A/B of competing complete DirectX implementations.
  The native ARM64 Windows guest path is not a same-device Android control.
  Projected saving before native work and gate costs fails the gate.
  Proceed with the selective alternative on the same Vulkan backend.
* PASSED · EXP-016 feasibility control from 7d7e200. [Procedure,
  original failure and device results](CONTROL.md). Shared correction
  in src/direct3d_state.h, src/x86_ddhal.cpp, src/x86_dx_driver.cpp.
  0 completed SDK demo frames before the correction, 600 per S9 run
  afterward. The T&L comparison produced the same guest rate. Standard
  HAL image parity FAILED. No supported adapter shipped. Continue with
  presentation evidence, retain the original installation path.
