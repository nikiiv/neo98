#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Synthetic Android regression tests on desktop CI hosts. No APK, drive or adb."""
import argparse
import os
from pathlib import Path
import platform
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "build/android/synthetic"
sys.path[:0] = [str(ROOT), str(ROOT / "tools")]


def compile_test(name, *args, env=None):
    binary = OUT / name
    subprocess.run([os.environ.get("CXX", "clang++"), "-std=c++20", "-O2", "-UNDEBUG",
                    *args, "-o", binary], cwd=ROOT, env=env, check=True)
    return binary


def common():
    subprocess.run([sys.executable, "-B", "-m", "unittest", "discover", "-s", HERE], cwd=ROOT, check=True)
    subprocess.run([sys.executable, "-B", HERE / "installer/test_preview.py"], cwd=ROOT, check=True)
    package = HERE / "src/main/java/org/neo98/android"
    subprocess.run(["javac", "-encoding", "UTF-8", "-d", OUT, package / "MacMachine.java",
                    "tools/MacMachineTest.java", package / "SystemOption.java", package / "GamepadState.java",
                    "tools/TestAndroidSystemOptions.java", "tools/TestAndroidGamepad.java"], cwd=ROOT, check=True)
    java = ["java", "-ea", "-cp", OUT]
    subprocess.run([*java, "org.neo98.android.TestAndroidGamepad"], check=True)
    with tempfile.TemporaryDirectory(dir=OUT) as tmp:
        subprocess.run([*java, "org.neo98.android.MacMachineTest", tmp], check=True)
    cases = subprocess.check_output([*java, "org.neo98.android.TestAndroidSystemOptions"])
    binary = compile_test("system", "-DNEO98_TIMINGS", HERE / "test_system_options.cpp")
    subprocess.run([binary], input=cases, cwd=OUT, check=True)
    for source in ("tools/test_android_pointer_motion.cpp", "tools/test_android_network.cpp",
                   "tools/test_android_desktop_scale.cpp", "tools/test_host_surface_pixels.cpp",
                   "platform/android/test_state_slots.cpp", "platform/android/scale_bench.cpp"):
        name = Path(source).stem
        binary = compile_test(name, source)
        subprocess.run([binary] + (["--check"] if name == "scale_bench" else []), cwd=OUT, check=True)
        print(name, "PASS", flush=True)


def fex():
    import build_fex_host
    import neo98
    from fex_bench import check
    if sys.platform != "darwin" or platform.machine() != "arm64":
        raise RuntimeError("The FEX suite needs an Apple Silicon runner")
    libraries = build_fex_host.libraries()
    binary = compile_test("fex", *build_fex_host.compile_flags(), "-DNEO98_NO_UNICORN",
                          HERE / "fex_bench.cpp", "tools/host_fex_cpu.cpp", "src/x86_cpu.cpp",
                          "src/x86_address_space.cpp", *libraries, env=neo98.tool_environment())
    traces = {}
    for limit in (300, 64, 4000):
        for exits in ("shared", "inline"):
            env = {k: v for k, v in os.environ.items() if not k.startswith("NEO98_FEX_")}
            env["NEO98_FEX_MAXINST"] = str(limit)
            if exits == "inline":
                env["NEO98_FEX_INLINE_BUDGET"] = "1"
            for mode in (["long"] if limit == 4000 else ["", "budget", "single"]):
                print(f"FEX limit={limit} exits={exits} mode={mode or 'free'}", flush=True)
                output = subprocess.check_output([binary] + ([mode] if mode else []), cwd=OUT, env=env, timeout=90)
                print(output.decode(), end="")
                # The long fixture checks the protected store, exact PC and counts internally.
                result = output if mode == "long" else check(output, mode)
                if traces.setdefault((limit, mode), result) != result:
                    raise ValueError("Inline and shared exits disagree on results or resume PCs")
    if traces[300, "budget"] == traces[64, "budget"]:
        raise ValueError("Short blocks did not change any budget boundaries")


def vulkan():
    from build_vulkan_shaders import generate
    if sys.platform != "linux":
        raise RuntimeError("The offscreen Vulkan suite needs Linux")
    cache = compile_test("cache", HERE / "test_vulkan_cache.cpp")
    subprocess.run([cache], cwd=OUT, check=True)
    shaders = OUT / "vulkan_shaders.h"
    generate(shaders)
    binary = compile_test("vulkan", "-DNEO98_TIMINGS", "-DNEO98_TEST_GPU_BATCHING",
                          f'-DNEO98_VULKAN_SHADERS_HEADER="{shaders}"', "tools/test_vulkan.cpp",
                          "tools/host_vulkan.cpp", "tools/vulkan_program.cpp", "src/d3d_shader_msl.cpp",
                          "-lvulkan", "-ldl")
    env = dict(os.environ, NEO98_GPU="vulkan")
    env.pop("NEO98_D3D_DITHER", None)
    work = {}
    for case in ("", "batch", "strips", "disjoint", "fanSets", "bindings", "descriptors",
                 "clearUpload", "fastColor", "combinedCopy", "all"):
        print(f"Vulkan {case or 'default'}", flush=True)
        output = subprocess.check_output([binary] + ([case] if case else []), cwd=OUT, env=env,
                                         timeout=120, text=True)
        print(output, end="")
        if "SKIP" in output or "VULKAN PASS:" not in output:
            raise ValueError("Incomplete Vulkan coverage")
        row, = (line for line in output.splitlines() if line.startswith("work "))
        work[case] = {k: int(v) for k, v in (pair.split("=") for pair in row.split()[1:])}
    reference = work[""]
    for row in work.values():
        for key in ("draws", "uploads", "readbacks"):
            if not row[key] or row[key] != reference[key]:
                raise ValueError(f"Vulkan workload changed: {key}")
    if reference["binds"] >= work["bindings"]["binds"]:
        raise ValueError("Binding reuse did not reduce commands")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("suite", choices=["common", "fex", "vulkan", "host"], nargs="?", default="host")
    suite = parser.parse_args().suite
    OUT.mkdir(parents=True, exist_ok=True)
    if suite in ("common", "host"):
        common()
    if suite == "host":
        suite = "fex" if sys.platform == "darwin" else "vulkan"
    if suite == "fex":
        fex()
    elif suite == "vulkan":
        vulkan()
    print("SYNTHETIC PASS", suite)
