# SPDX-License-Identifier: GPL-2.0-or-later
import unittest

from system_summary import PATHS, verify


def capture(*disabled, limit=300, exits="shared"):
    paths = " ".join(f"{key}={int(key not in disabled)}" for key in PATHS)
    return (f"FEX maxinst={limit}\nFEX exits={exits}\nstate probe rebuilt=1\ngpu=Vulkan: device\n"
            f"guest started mode=desktop cpu=FEX\npaths {paths}\n"
            f"sample ms=1000 displayed=40 frames=50 draws=300 merged={0 if 'batch' in disabled else 10} "
            "submits=51 readbacks=50 jit=1 mode=1280x1024x16\n")


class SystemTest(unittest.TestCase):
    def test_dependencies(self):
        verify("batch", capture("batch", "strips", "disjoint", "fanSets"))
        verify("disjoint", capture("disjoint", "fanSets"))
        verify("fanSets", capture("fanSets"))
        with self.assertRaises(ValueError):
            verify("disjoint", capture("disjoint"))

    def test_stale_or_unexercised_settings(self):
        for case in (*PATHS, "shortBlocks", "sharedExits"):
            with self.subTest(case=case), self.assertRaises(ValueError):
                verify(case, capture())
        verify("shortBlocks", capture(limit=64))
        verify("sharedExits", capture(exits="inline"))
        verify("default", capture())

    def test_incomplete_capture(self):
        for old, new in (("draws=300", "draws=0"), ("merged=10", "merged=0"), ("paths ", ""),
                         ("rebuilt=1", "rebuilt=0"), ("displayed=40", "displayed=0")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                verify("control", capture().replace(old, new))
