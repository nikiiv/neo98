#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Build a Windows machine-state field table for one unstripped NDK image."""
import argparse
import json
import os
from pathlib import Path
import shlex
import tempfile
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
# Select the target before the host's default ELF/libstdc++ setup.
previous = os.environ.get("NEO98_STATE_TARGET")
try:
    os.environ["NEO98_STATE_TARGET"] = "android"
    import state_layout as layout
finally:
    if previous is None:
        del os.environ["NEO98_STATE_TARGET"]
    else:
        os.environ["NEO98_STATE_TARGET"] = previous
from state_layout_elf import install


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("database", type=Path)
    parser.add_argument("library", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    cache = args.database.with_name("CMakeCache.txt").read_text().splitlines()
    output_dir = next((Path(row.split("=", 1)[1]) for row in cache
                       if row.startswith("CMAKE_LIBRARY_OUTPUT_DIRECTORY:")), None)
    if not output_dir or (output_dir / "libneo98.so").resolve() != args.library.resolve():
        parser.error("Library and compile database must come from the same NDK build")
    objects = {}
    for entry in json.loads(args.database.read_text()):
        source = Path(entry["file"]).resolve()
        if source.parent == ROOT / "src" and source.suffix == ".cpp":
            flags = shlex.split(entry["command"])
            if source.name == "x86_state_machine.cpp" and "-DNEO98_STATE_PROBE" not in flags:
                parser.error("Build assembleDebug with -PstateOpt first")
            tools = Path(flags[0]).parent
            objects[source] = Path(entry["directory"]) / flags[flags.index("-o") + 1]
    if ROOT / "src/x86_state_machine.cpp" not in objects:
        parser.error("Expected the Android runtime compile database")
    layout.CACHE = ROOT / "build/android/state-cache" / "runtime"
    install(layout, android_tools=tools, objects=objects)
    import state_frames as frames
    frames.CACHE = ROOT / "build/android/state-cache/frames"
    frames.LIST = ROOT / "src/state_rules/frames.linux.calls"
    frames.ANDROID_TOOLS = tools
    # Same frame classifications as Linux. NDK 29 / LLVM 21 emits a
    # different number of direct and inlined sites (EXP-024).
    counts = {"Api": 13, "ButtonProcedure": 5, "ContinueCreateWindow::lambda::call": 10,
              "DeliverApcs": 1, "NlsExtendedApi": 3, "PropertySheetEnvironment::Phase": 33,
              "ResumeInner": 2, "Win16OpenDialog::Phase": 14}
    reviewed = {"X86::Application::" + name: n for name, n in counts.items()}
    if frames.check(args.library, reviewed=reviewed):
        return 1
    types, variables, _ = layout.collect(args.library)
    # Never publish a partial table or one with unresolved fields.
    with tempfile.TemporaryDirectory(dir=args.output.parent) as tmp:
        table = Path(tmp) / "runtime.layout"
        problems = layout.check_and_write(args.library, table, types, variables, layout.read_rules())
        if problems:
            for problem in problems:
                print(problem)
            return 1
        table.replace(args.output)
    return 0


if __name__ == "__main__":
    sys.exit(main())
