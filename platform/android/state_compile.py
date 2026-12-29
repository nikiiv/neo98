#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Preserve NDK ABI and debug types with matching external LLVM opt and clang++ codegen."""
from pathlib import Path
import subprocess
import sys
import tempfile

opt, compiler, *flags = sys.argv[1:]
src = flags[flags.index("-c") + 1]
if Path(src).parent.name != "src":
    sys.exit(subprocess.call([compiler, *flags]))
obj = flags[flags.index("-o") + 1]
pipeline = subprocess.check_output([opt, "-passes=default<O2>", "-print-pipeline-passes",
                                    "-disable-output", "/dev/null"], text=True).strip()
# Same pass exclusion as the shared desktop native_build.py.
parts = pipeline.split(",")
if "globalopt" not in parts:
    raise RuntimeError("Review LLVM pipeline for this NDK")
pipeline = ",".join(p for p in parts if p != "globalopt")
with tempfile.TemporaryDirectory(dir=Path(obj).parent) as tmp:
    raw, ready = Path(tmp) / "raw.bc", Path(tmp) / "ready.bc"
    flags[flags.index("-o") + 1] = str(raw)
    subprocess.run([compiler, *flags, "-emit-llvm", "-Xclang", "-disable-llvm-passes"], check=True)
    subprocess.run([opt, "-passes=" + pipeline, raw, "-o", ready], check=True)
    backend = [f for f in flags if f.startswith(("--target=", "--sysroot=", "-O", "-march=", "-fPIC"))]
    subprocess.run([Path(opt).with_name("clang++"), *backend, "-Xclang", "-disable-llvm-passes", "-c", ready, "-o", obj], check=True)
