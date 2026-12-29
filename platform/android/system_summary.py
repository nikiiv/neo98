#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Validate one-option-at-a-time System tests from timed, restored guest logs."""
import argparse
from pathlib import Path
import re


PATHS = ("batch", "strips", "disjoint", "fanSets", "bindings", "descriptors",
         "compactVertices", "clearUpload", "fastColor", "combinedCopy", "fastScale",
         "alignPolls", "idleDeadlines")
CASES = ("control", *PATHS, "sharedExits", "shortBlocks", "default")


def verify(case, log):
    if case not in CASES:
        raise ValueError(f"Unknown option {case}")
    if (log.count("state probe rebuilt=1") != 1 or log.count("guest started mode=desktop cpu=FEX") != 1
            or "gpu=Vulkan:" not in log or "machine paused=1" in log):
        raise ValueError(f"{case}: need an uninterrupted restored desktop session")
    limit = "64" if case == "shortBlocks" else "300"
    exits = "inline" if case == "sharedExits" else "shared"
    if re.findall(r"FEX maxinst=(\d+)", log) != [limit] or re.findall(r"FEX exits=(\w+)", log) != [exits]:
        raise ValueError(f"{case}: wrong FEX mode")
    work = re.findall(r"sample ms=\d+ displayed=[1-9]\d* frames=\d+ draws=(\d+) merged=(\d+) "
                      r"submits=\d+ readbacks=(\d+) jit=\d+ mode=1280x1024x16", log)
    if not work or not int(work[-1][0]) or not int(work[-1][2]):
        raise ValueError(f"{case}: missing presented Vulkan workload")
    if bool(int(work[-1][1])) != (case != "batch"):
        raise ValueError(f"{case}: unexpected merge count")
    rows = re.findall(r"\bpaths (.*)", log)
    if not rows:
        raise ValueError(f"{case}: missing timed path counters")
    actual = dict(item.split("=") for item in rows[-1].split())
    disabled = {case}
    if case == "batch":
        disabled.update(("strips", "disjoint", "fanSets"))
    if case == "disjoint":
        disabled.add("fanSets")
    expected = {key: "0" if key in disabled else "1" for key in PATHS}
    if expected != actual:
        changed = sorted(k for k in expected.keys() | actual.keys() if actual.get(k) != expected.get(k))
        raise ValueError(f"{case}: unexpected or unexercised paths {changed}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    args = parser.parse_args()
    for case in CASES:
        verify(case, (args.folder / (case + ".log")).read_text())
        print(case, "PASS")
