#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Build a diagnostic JIT object without changing pinned sources or archives."""
from pathlib import Path
import shlex
import subprocess
import sys

build = Path(__file__).resolve().parents[2] / "build/android/fex/arm64-v8a"
target = "FEXCore/Source/CMakeFiles/FEXCore_object.dir/Interface/Core/JIT/JIT.cpp.o"
ninja, output, mode = sys.argv[1:]
command = subprocess.check_output([ninja, "-t", "commands", target], cwd=build, text=True)
args = shlex.split(command.splitlines()[-1])
source = Path(args[-1])
assert source.name == "JIT.cpp" and args[-2] == "-c"
text = source.read_text()


def insert(anchor, extra):
    global text
    assert text.count(anchor) == 1, anchor
    text = text.replace(anchor, extra + "\n" + anchor)


insert('namespace FEXCore::CPU {', """
extern "C" void NeoBlock(const void *, size_t, uint64_t);
""")
insert('  DebugData->HostCodeSize = CodeData.Size;',
       '  NeoBlock(CodeData.BlockBegin, CodeData.Size, Entry);')
if mode == "com":
    insert('namespace FEXCore::CPU {', """
extern "C" bool NeoObserve(uint64_t);
extern "C" void NeoMethod(uint64_t);
""")
    insert('        EmitEntryPoint(JITCodeHeaderLabel, CheckTF, BlockStartRIP);', """
        if (GuestMemBaseActive && NeoObserve(BlockStartRIP)) {
          SpillStaticRegs(TMP1);
          PushDynamicRegs(TMP1);
          LoadConstant(ARMEmitter::Size::i64Bit, ARMEmitter::Reg::r0, BlockStartRIP);
          LoadConstant(ARMEmitter::Size::i64Bit, ARMEmitter::Reg::r2, reinterpret_cast<uintptr_t>(NeoMethod));
          blr(ARMEmitter::Reg::r2);
          PopDynamicRegs();
          FillStaticRegs();
        }
""")
copy = Path(output).with_suffix(".cpp")
copy.write_text(text)
subprocess.run(args[:args.index("-MD")] + ["-iquote", str(source.parent),
               "-o", output, "-c", str(copy)], cwd=build, check=True)
