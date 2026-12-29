# SPDX-License-Identifier: GPL-2.0-or-later
import unittest

from fex_bench import check


class BudgetTest(unittest.TestCase):
    def test_only_primers_may_compile_after_cold_start(self):
        rows = []
        for case in ("inline", "calls"):
            for phase in ["cold", "prime", "prime", "prime", *(["warm"] * 5), "invalidate"]:
                count = int(phase != "warm")
                rows.append(f"case={case} phase={phase} result=abc exits=7 trace=aa "
                            f"translations={count} compile_ns={count}")
        data = "\n".join(rows).encode()
        self.assertEqual(len(check(data, "budget")), 20)
        for bad in (data.replace(b"translations=0", b"translations=1", 1),
                    data.replace(b"compile_ns=0", b"compile_ns=1", 1),
                    data.replace(b"exits=7", b"exits=0", 1),
                    data.replace(b"phase=prime", b"phase=warm", 1)):
            with self.assertRaises(ValueError):
                check(bad, "budget")
