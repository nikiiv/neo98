# SPDX-License-Identifier: GPL-2.0-or-later
"""Plain char may share an encoding with raw bytes on ARM64."""
from types import SimpleNamespace
import unittest

from machine_layout import layout

DebugEntry = layout.Die


class MachineLayoutTest(unittest.TestCase):
    def test_literal_and_bytes(self):
        unit = SimpleNamespace(types={}, dies={})
        for i, (name, encoding) in enumerate([("char", "unsigned_char"), ("unsigned char", "unsigned_char"),
                                             ("char", "signed_char")]):
            entry = DebugEntry(i, "DW_TAG_base_type", None)
            entry.attributes.update(DW_AT_name=f'"{name}"', DW_AT_encoding="DW_ATE_" + encoding,
                                  DW_AT_byte_size="0x01")
            unit.dies[i] = entry
        table = {}
        self.assertEqual([layout.describe(unit, i, table) for i in unit.dies], ["char1", "int1", "int1s"])

    def test_android_vector_capacity_offset(self):
        unit = SimpleNamespace(types={}, dies={}, android=True)
        scope = DebugEntry(0, "DW_TAG_namespace", None)
        scope.attributes["DW_AT_name"] = "std"
        vector = DebugEntry(1, "DW_TAG_class_type", scope)
        vector.attributes.update(DW_AT_name="vector<int>", DW_AT_byte_size="24")
        unit.dies[2] = DebugEntry(2, "DW_TAG_base_type", None)
        unit.dies[2].attributes.update(DW_AT_name="int", DW_AT_encoding="DW_ATE_signed", DW_AT_byte_size="4")
        param = DebugEntry(3, "DW_TAG_template_type_parameter", vector)
        param.attributes["DW_AT_type"] = "0x02"
        vector.children.append(param)
        for i, name in enumerate(("__begin_", "__end_", "__cap_")):
            field = DebugEntry(4 + i, "DW_TAG_member", vector)
            field.attributes.update(DW_AT_name=name, DW_AT_data_member_location=str(i * 8))
            vector.children.append(field)
        self.assertEqual(layout.container(unit, vector, {}, 0)[0], "vector<int4s>")
        vector.children[-1].attributes["DW_AT_data_member_location"] = "12"
        self.assertIsNone(layout.container(unit, vector, {}, 0))
