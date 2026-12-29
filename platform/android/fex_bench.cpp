// SPDX-License-Identifier: GPL-2.0-or-later
// Cold and warm execution of the same x86 loop through the shared CPU adapter.
#include "../../src/x86_cpu.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#ifdef __ANDROID__
#include "fex_counters.h"
#else
#include <FEXCore/Core/Context.h>
static unsigned long long GuestTranslations() { return NEO98FexStats.Compiles; }
static unsigned long long GuestCompileNs() { return NEO98FexStats.CompileNs; }
#endif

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

struct BudgetTrace {
    unsigned period, exits = 0;
    uint64_t hash = 14695981039346656037ull;
    static void Visit(Cpu &cpu, unsigned address, void *opaque)
    {
        auto &trace = *static_cast<BudgetTrace *>(opaque);
        trace.hash = (trace.hash ^ address) * 1099511628211ull;
        ++trace.exits;
        cpu.Budget(trace.period);
    }
};

// Stress the AArch64 bit-test range. Each add [edx],eax requires a
// load, add and store. End with a protected store to check the fault
// map after the emitter restarts with a long branch.
bool LongBlock()
{
    Cpu *raw = nullptr;
    if (CreateCpu(CpuBackend::Fex, raw)) return false;
    std::unique_ptr<Cpu> cpu(raw);
    constexpr unsigned Adds = 3200;
    std::vector<unsigned char> code;
    for (unsigned i = 0; i != Adds; ++i) code.insert(code.end(), {0x01, 0x02});
    const unsigned fault = Code + code.size();
    code.insert(code.end(), {0x89, 0x03}); // mov [ebx],eax
    if (cpu->Map(Code, Size, Prot::Read | Prot::Write) ||
        cpu->Map(Stack, Size, Prot::Read | Prot::Write) ||
        cpu->Write(Code, code.data(), code.size()) ||
        cpu->Protect(Code, Size, Prot::Read | Prot::Exec) ||
        cpu->Set(Reg::Esp, Stack + Size) || cpu->Set(Reg::Edx, Stack) ||
        cpu->Set(Reg::Ebx, Code) || cpu->Set(Reg::Eax, 1)) return false;
    bool counted = false;
    BudgetTrace trace{1};
    if (cpu->SetBudgetHook(BudgetTrace::Visit, &trace, counted) || !counted) return false;
    cpu->Budget(0);
    const auto before = GuestTranslations();
    unsigned value, pc;
    const unsigned error = cpu->Run(Code, fault + 2);
    if (cpu->Get(Reg::Eip, pc) || cpu->Read(Stack, &value, sizeof value)) return false;
    printf("long-block exits=%u translations=%llu error=%u pc=%08x adds=%u\n",
           trace.exits, GuestTranslations() - before, error, pc, value);
    return trace.exits == 1 && GuestTranslations() - before == 1 &&
           error == CpuError::WriteProtected && pc == fault && value == Adds;
}

bool Trial(bool calls, unsigned period)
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
    bool counted = false;
    BudgetTrace trace{period};
    if (period && (cpu->SetBudgetHook(BudgetTrace::Visit, &trace, counted) || !counted)) return false;
    auto run = [&](const char *phase, unsigned iterations) {
        constexpr unsigned Seed = 0x12345678;
        if (cpu->Set(Reg::Esp, Stack + Size) || cpu->Set(Reg::Eax, Seed) ||
            cpu->Set(Reg::Ecx, iterations)) return false;
        trace = BudgetTrace{period};
        cpu->Budget(period ? period : 0x7fffffff);
        auto count = GuestTranslations(), ns = GuestCompileNs();
        const auto start = std::chrono::steady_clock::now();
        if (cpu->Run(Code, stop)) return false;
        const auto wall = std::chrono::steady_clock::now() - start;
        unsigned value, sp;
        if (cpu->Get(Reg::Eax, value) || cpu->Get(Reg::Esp, sp) ||
            sp != Stack + Size || value != Reference(iterations, Seed)) return false;
        if (period && !trace.exits) return false;
        printf("case=%s phase=%s iterations=%u result=%08x exits=%u trace=%016llx translations=%llu compile_ns=%llu wall_ns=%lld\n",
               calls ? "calls" : "inline", phase, iterations, value, trace.exits,
               static_cast<unsigned long long>(trace.hash), GuestTranslations() - count,
               GuestCompileNs() - ns, static_cast<long long>(std::chrono::duration_cast<std::chrono::nanoseconds>(wall).count()));
        return true;
    };
    if (period == 1) return run("single", 8);
    if (!run("cold", 64)) return false;
    // Resuming on a block inside a multiblock may compile a new entry.
    // Exercise the full budget schedule before timing the steady state.
    if (period)
        for (unsigned i = 0; i != 3; ++i)
            if (!run("prime", 1024)) return false;
    for (unsigned i = 0; i != 5; ++i)
        if (!run("warm", 1024)) return false;
    return !cpu->InvalidateCode(Code, Size) && run("invalidate", 64);
}
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "long")) return LongBlock() ? 0 : 1;
    unsigned period = 0;
    if (argc == 2 && !strcmp(argv[1], "budget")) period = 256;
    else if (argc == 2 && !strcmp(argv[1], "single")) period = 1;
    else if (argc != 1) return 2;
    if (Trial(false, period) && Trial(true, period)) return 0;
    fprintf(stderr, "FEX workload failed execution or reference check\n");
    return 1;
}
