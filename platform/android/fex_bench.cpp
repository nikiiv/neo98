// SPDX-License-Identifier: GPL-2.0-or-later
// Cold and warm execution of the same x86 loop through the APK's CPU adapter.
#include "../../src/x86_cpu.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>

#include "fex_counters.h"

namespace
{
using namespace X86;
constexpr unsigned Code = 0x1000000, Stack = 0x2000000, Size = 0x10000;
constexpr unsigned Groups = 256;

unsigned Reference(unsigned iterations, unsigned seed)
{
    unsigned v = seed;
    while (iterations--)
        for (unsigned i = 0; i < Groups; ++i)
        {
            v = v * 13 + (i % 97 + 1);
            if (v & 4) v ^= 29;
            v = (v << 3) | (v >> 29);
        }
    return v;
}

bool Trial(bool calls)
{
    Cpu *raw = nullptr;
    if (CreateCpu(CpuBackend::Fex, raw)) return false;
    std::unique_ptr<Cpu> cpu(raw);
    // Rotate either inline or through one shared subroutine. This exercises
    // both forward branches and many different return PCs with equal results.
    std::vector<unsigned char> code;
    auto relative = [&](unsigned target) {
        const unsigned delta = target - (code.size() + 4);
        for (unsigned i = 0; i != 4; ++i) code.push_back(delta >> (8 * i));
    };
    constexpr unsigned Rotate = Size - 16;
    for (unsigned i = 0; i < Groups; ++i)
    {
        code.insert(code.end(), {
            0x6b, 0xc0, 13,                                      // imul eax,eax,13
            0x83, 0xc0, static_cast<unsigned char>(i % 97 + 1),  // add eax,constant
            0xa8, 4, 0x74, 3, 0x83, 0xf0, 29});                 // test al,4 / jz / xor eax,29
        if (calls)
        {
            code.push_back(0xe8);
            relative(Rotate);
        }
        else code.insert(code.end(), {0xc1, 0xc0, 3});
    }
    code.insert(code.end(), {0x49, 0x0f, 0x85}); // dec ecx / jnz loop
    relative(0);
    const auto stop = Code + code.size();
    if (code.size() >= Rotate) return false;
    code.resize(Rotate, 0xcc);
    code.insert(code.end(), {0xc1, 0xc0, 3, 0xc3}); // rol eax,3 / ret
    if (cpu->Map(Code, Size, Prot::Read | Prot::Write) ||
        cpu->Map(Stack, Size, Prot::Read | Prot::Write) ||
        cpu->Write(Code, code.data(), code.size()) ||
        cpu->Protect(Code, Size, Prot::Read | Prot::Exec))
        return false;
    auto run = [&](const char *phase, unsigned iterations) {
        constexpr unsigned Seed = 0x12345678;
        if (cpu->Set(Reg::Esp, Stack + Size) || cpu->Set(Reg::Eax, Seed) ||
            cpu->Set(Reg::Ecx, iterations)) return false;
        cpu->Budget(0x7fffffff);
        auto count = GuestTranslations(), ns = GuestCompileNs();
        const auto start = std::chrono::steady_clock::now();
        if (cpu->Run(Code, stop)) return false;
        const auto wall = std::chrono::steady_clock::now() - start;
        unsigned value, sp;
        if (cpu->Get(Reg::Eax, value) || cpu->Get(Reg::Esp, sp) ||
            sp != Stack + Size || value != Reference(iterations, Seed)) return false;
        printf("case=%s phase=%s iterations=%u result=%08x translations=%llu compile_ns=%llu wall_ns=%lld\n",
               calls ? "calls" : "inline", phase, iterations, value, GuestTranslations() - count,
               GuestCompileNs() - ns, static_cast<long long>(std::chrono::duration_cast<std::chrono::nanoseconds>(wall).count()));
        return true;
    };
    if (!run("cold", 64)) return false;
    for (unsigned i = 0; i != 5; ++i)
        if (!run("warm", 1024)) return false;
    return !cpu->InvalidateCode(Code, Size) && run("invalidate", 64);
}
}

int main()
{
    if (Trial(false) && Trial(true)) return 0;
    fprintf(stderr, "FEX workload failed execution or reference check\n");
    return 1;
}
