// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/x86_cpu.h"
#include "fex_counters.h"
#include <FEXCore/Core/Context.h>
#include <android/log.h>
#include <memory>
#include "../../src/host_shared_memory.h"

namespace
{
using namespace X86;
constexpr unsigned Code = 0x1000000, Data = 0x2000000, Stop = Code + 0x100;

bool Probe(Cpu &cpu)
{
    // call function; cmp eax,42; je stop_jump; inc eax; jmp Stop; mov eax,42; ret
    const uint8_t program[] = {
        0xe8, 11, 0, 0, 0, 0x83, 0xf8, 42, 0x74, 1, 0x40,
        0xe9, 0xf0, 0, 0, 0, 0xb8, 42, 0, 0, 0, 0xc3};
    // mov [Data],eax
    const uint8_t store[] = {0xa3, 0, 0, 0, 2};
    if (cpu.Map(Code, 4096, Prot::All) || cpu.Map(Data, 8192, Prot::Read | Prot::Write) ||
        cpu.Write(Code, program, sizeof program) || cpu.Write(Code + 64, store, sizeof store) ||
        cpu.Protect(Code, 4096, Prot::Read | Prot::Exec))
        return false;
    bool counted = false;
    unsigned blocks = 0;
    auto trace = [](Cpu &engine, unsigned address, void *context) {
        ++*static_cast<unsigned *>(context);
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "FEX block=%08x", address);
        engine.Budget(1);
    };
    if (cpu.SetBudgetHook(trace, &blocks, counted) || !counted)
        return false;
    auto run = [&](unsigned expected) {
        unsigned eax = 0;
        blocks = 0;
        cpu.Budget(1);
        auto before = NEO98FexStats.Compiles;
        if (cpu.Set(Reg::Esp, Data + 8192) || cpu.Run(Code, Stop) || cpu.Get(Reg::Eax, eax))
            return false;
        auto count = NEO98FexStats.Compiles - before;
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "FEX x86=%x eax=%u translations=%llu",
                            Code, eax, (unsigned long long)count);
        return eax == expected && count > 0 && blocks > 0;
    };
    if (!run(42))
        return false;
    const uint8_t patch = 6;
    if (cpu.Protect(Code, 4096, Prot::All) || cpu.Write(Code + 17, &patch, 1) ||
        cpu.InvalidateCode(Code, sizeof program) || cpu.Protect(Code, 4096, Prot::Read | Prot::Exec) || !run(7))
        return false;
    cpu.Budget(0x7fffffff);
    if (cpu.SetBudgetHook(nullptr, nullptr, counted) || cpu.Protect(Data, 4096, Prot::Read))
        return false;
    unsigned error = cpu.Run(Code + 64, Code + 64 + sizeof store);
    unsigned value = 0;
    __android_log_print(ANDROID_LOG_INFO, "Neo98", "FEX store error=%u expected=%u", error, CpuError::WriteProtected);
    if (error != CpuError::WriteProtected || cpu.Read(Data, &value, sizeof value) || value ||
        cpu.Protect(Data, 4096, Prot::Read | Prot::Write) ||
        cpu.Run(Code + 64, Code + 64 + sizeof store) ||
        cpu.Read(Data, &value, sizeof value) || value != 7)
        return false;

    // A guest store through one alias must be visible to the second mapping
    // and the host. Remapping a private page there must start at zero.
    constexpr unsigned page = 4096;
    auto *host = static_cast<unsigned *>(HostSharedMemory::Allocate(page));
    if (!host) return false;
    bool passed = !cpu.Unmap(Data, 2 * page) &&
                  !cpu.MapHost(Data, page, Prot::Read | Prot::Write, host) &&
                  !cpu.MapHost(Data + page, page, Prot::Read, host) &&
                  !cpu.Run(Code + 64, Code + 64 + sizeof store) && host[0] == 7 &&
                  !cpu.Read(Data + page, &value, sizeof value) && value == 7 &&
                  !cpu.Unmap(Data, page) && !cpu.Map(Data, page, Prot::All) &&
                  !cpu.Read(Data, &value, sizeof value) && !value &&
                  !cpu.Read(Data + page, &value, sizeof value) && value == 7;
    cpu.Unmap(Data, 2 * page);
    HostSharedMemory::Free(host);
    __android_log_print(ANDROID_LOG_INFO, "Neo98", "FEX aliases %s", passed ? "PASS" : "FAIL");
    if (!passed) return false;

    // A guest can ask for its CPU brand on any Android scheduler core.
    // Neo98 advertises one CPU, so leaf 1 must always return APIC ID 0.
    const uint8_t identify[] = {
        0xb8, 2, 0, 0, 0x80, 0x0f, 0xa2, // mov eax,80000002h; cpuid
        0x89, 0xc6,                     // mov esi,eax
        0xb8, 1, 0, 0, 0, 0x0f, 0xa2}; // mov eax,1; cpuid
    unsigned topology = 0;
    if (cpu.Protect(Code, 4096, Prot::All) || cpu.Write(Code + 128, identify, sizeof identify) ||
        cpu.Protect(Code, 4096, Prot::Read | Prot::Exec) ||
        cpu.Run(Code + 128, Code + 128 + sizeof identify) || cpu.Get(Reg::Ebx, topology) ||
        (topology >> 16) != 1 || cpu.Get(Reg::Esi, value) || !value)
        return false;
    __android_log_print(ANDROID_LOG_INFO, "Neo98", "FEX CPUID brand=%08x cores=1 apic=0", value);

    return true;
}
}

void ProbeCpu()
{
    X86::Cpu *raw = nullptr;
    auto error = X86::CreateCpu(X86::CpuBackend::Fex, raw);
    std::unique_ptr<X86::Cpu> cpu(raw);
    bool passed = !error && cpu && Probe(*cpu);
    __android_log_print(passed ? ANDROID_LOG_INFO : ANDROID_LOG_ERROR, "Neo98",
                        "FEX probe %s open=%u", passed ? "PASS" : "FAIL", error);
}
#if defined(NEO98_TIMINGS) || defined(NEO98_STATE_PROBE)
unsigned long long GuestCompileNs()
{
    return NEO98FexStats.CompileNs;
}
#endif
#if defined(NEO98_DX_PROBE) || defined(NEO98_STATE_PROBE)
unsigned long long GuestCacheClears()
{
    return NEO98FexStats.Clears;
}
#endif

unsigned long long GuestTranslations()
{
    return NEO98FexStats.Compiles;
}
