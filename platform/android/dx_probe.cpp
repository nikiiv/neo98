// SPDX-License-Identifier: GPL-2.0-or-later
#include "dx_probe.h"
#include <android/log.h>
#include <atomic>
#include <map>
#include <signal.h>
#include <string>
#include <strings.h>
#include <sys/ucontext.h>
#include <unistd.h>

namespace DxProbe
{
namespace
{
// Only the worker gets the CPU timer. Never inspect JIT metadata, guest
// pointers, locks, or the interrupted thread's C++ containers in the handler.
constexpr unsigned capacity = 4096;
std::atomic<uintptr_t> samples[capacity];
std::atomic<unsigned> count{};
static_assert(std::atomic<uintptr_t>::is_always_lock_free && std::atomic<unsigned>::is_always_lock_free);
void Sample(int, siginfo_t *info, void *ctx)
{
    if (info->si_code != SI_TIMER) return;
    unsigned index = count.fetch_add(1, std::memory_order_relaxed);
    samples[index % capacity].store(static_cast<ucontext_t *>(ctx)->uc_mcontext.pc, std::memory_order_relaxed);
}

struct Region { uintptr_t end; unsigned rip; };
struct Module { uint64_t end; std::string name; };
std::map<uintptr_t, Region> blocks;
std::map<uintptr_t, uintptr_t> dispatchers;
std::map<unsigned, Module> modules;
bool active;
uint64_t CpuTime()
{
    timespec ts{};
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
    return ts.tv_sec * 1000000000ul + ts.tv_nsec;
}
}

extern "C" void NeoBlock(const void *start, size_t size, uint64_t rip)
{
    if (!active) return;
    auto pc = reinterpret_cast<uintptr_t>(start);
    blocks[pc] = {pc + size, unsigned(rip)};
}

void Dispatcher(uintptr_t begin, uintptr_t end)
{
    if (active && begin < end) dispatchers[begin] = end;
}

void Unload(unsigned base)
{
    if (active && modules.erase(base))
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "dxunload %08x", base);
}

void Image(const char *name, unsigned base, unsigned size)
{
    if (!active) return;
    auto &m = modules[base];
    if (m.name == name && m.end == uint64_t(base) + size) return;
    m = {uint64_t(base) + size, name};
    __android_log_print(ANDROID_LOG_INFO, "Neo98", "dximage %s %08x %x", name, base, size);
}

static const char *Owner(unsigned rip)
{
    auto m = modules.upper_bound(rip);
    if (m == modules.begin() || rip >= (--m)->second.end) return "";
    return m->second.name.c_str();
}

extern "C" bool NeoObserve(uint64_t rip)
{
    auto name = Owner(unsigned(rip));
    return !strcasecmp(name, "ddraw.dll") || !strcasecmp(name, "d3dim700.dll") ||
           !strcasecmp(name, "d3dim.dll");
}

struct Calls { unsigned slot[64]{}, rhw{}, xyz{}; };
static std::map<unsigned, Calls> methods;

void Method(unsigned pc, unsigned sp, Word read)
{
    unsigned caller = read(sp);
    if (!caller || NeoObserve(caller) || !*Owner(caller)) return;
    unsigned table = read(read(sp + 4));
    // Device vtables can be allocated on the guest heap. Require a DX
    // implementation of IUnknown rather than an image-backed table.
    if (!table || (!NeoObserve(table) && !NeoObserve(read(table)))) return;
    for (unsigned slot = 0; slot < 64; ++slot)
    {
        if (read(table + 4 * slot) != pc) continue;
        auto &c = methods[table];
        ++c.slot[slot];
        if (slot == 25 || slot == 26)
        {
            unsigned format = read(sp + 12) & 14;
            c.rhw += format == 4;
            c.xyz += format == 2;
        }
        // Slot 4 has unrelated meanings on other interfaces. Only log
        // recognized full GUIDs, never arbitrary callback or object bytes.
        if (slot == 0 || slot == 4)
        {
            struct Id { unsigned words[4]; const char *name; };
            static constexpr Id ids[] = {
                {{0xf5049e77, 0x11d24861, 0xa00007a4, 0xa82906c9}, "IDirect3D7"},
                {{0x84e63de0, 0x11cf46aa, 0x00006f81, 0x6e1520c0}, "HAL"},
                {{0xf5049e78, 0x11d24861, 0xa00007a4, 0xa82906c9}, "TnLHAL"},
                {{0xa4665c60, 0x11cf2673, 0xaa001aa3, 0x5633b900}, "RGB"},
            };
            unsigned guid = read(sp + 8);
            for (auto &id : ids)
                if (read(guid) == id.words[0] && read(guid + 4) == id.words[1] &&
                    read(guid + 8) == id.words[2] && read(guid + 12) == id.words[3])
                    __android_log_print(ANDROID_LOG_INFO, "Neo98", "dxguid caller=%s table=%08x slot=%u iid=%s",
                                        Owner(caller), table, slot, id.name);
        }
        return;
    }
}

Session::Session(bool enable)
{
    if (!enable) return;
    int sig = SIGRTMAX;
    struct sigaction action{};
    if (sigaction(sig, nullptr, &old) || old.sa_handler != SIG_DFL) return;
    action.sa_sigaction = Sample;
    action.sa_flags = SA_SIGINFO | SA_RESTART | SA_ONSTACK;
    sigemptyset(&action.sa_mask);
    if (sigaction(sig, &action, nullptr)) return;
    sigevent ev{};
    ev.sigev_notify = SIGEV_THREAD_ID;
    ev.sigev_notify_thread_id = gettid();
    ev.sigev_signo = sig;
    itimerspec spec{{0, 1703000}, {0, 1703000}};
    if (!timer_create(CLOCK_THREAD_CPUTIME_ID, &ev, &timer))
    {
        if (!timer_settime(timer, 0, &spec, nullptr))
        {
            active = armed = true;
            last = CpuTime();
            return;
        }
        timer_delete(timer);
    }
    sigaction(sig, &old, nullptr);
}

Session::~Session()
{
    if (!armed) return;
    timer_delete(timer);
    sigaction(SIGRTMAX, &old, nullptr);
    active = false;
    blocks.clear();
    dispatchers.clear();
    modules.clear();
    methods.clear();
    packet = {};
    count = 0;
}

void Session::Report()
{
    if (!armed)
    {
        __android_log_print(ANDROID_LOG_ERROR, "Neo98", "DX CPU sampling unavailable");
        return;
    }
    auto now = CpuTime();
    unsigned n = count.load() - consumed;
    std::map<std::string, unsigned> hits;
    unsigned jit = 0, dispatch = 0;
    for (unsigned i = 0; i < n && i < capacity; ++i)
    {
        uintptr_t pc = samples[(i + consumed) % capacity].load();
        auto dispatcher = dispatchers.upper_bound(pc);
        if (dispatcher != dispatchers.begin() && pc < std::prev(dispatcher)->second)
        {
            ++dispatch;
            continue;
        }
        auto block = blocks.upper_bound(pc);
        if (block == blocks.begin() || pc >= (--block)->second.end) continue;
        ++jit;
        auto rip = block->second.rip;
        auto name = Owner(rip);
        ++hits[*name ? name : "unknown"];
    }
    // Consume only the prefix that existed on entry. Signals can arrive
    // during the report. Leave those PCs for the following interval.
    consumed += n;
    __android_log_print(ANDROID_LOG_INFO, "Neo98", "fexpc dispatcher=%u ranges=%zu lost=%u",
                        dispatch, dispatchers.size(), n > capacity ? n - capacity : 0);
    __android_log_print(ANDROID_LOG_INFO, "Neo98", "dxpc cpu_ns=%lu samples=%u jit_pc=%u blocks=%zu",
                        now - last, n, jit, blocks.size());
    last = now;
    for (auto &[name, value] : hits)
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "dxhit %s %u", name.c_str(), value);
    for (auto &[table, c] : methods)
    {
        std::string fields;
        for (unsigned i = 0; i < 64; ++i)
            if (c.slot[i]) fields += " m" + std::to_string(i) + "=" + std::to_string(c.slot[i]);
        if (!fields.empty())
            __android_log_print(ANDROID_LOG_INFO, "Neo98", "dxcom table=%08x rhw=%u xyz=%u%s",
                                table, c.rhw, c.xyz, fields.c_str());
    }
    methods.clear();
    auto &p = packet;
    __android_log_print(ANDROID_LOG_INFO, "Neo98",
        "dxdp packets=%lu commands=%lu command_bytes=%lu vertex_bytes=%lu prefix_bytes=%lu copies=%lu growth=%lu "
        "user=%lu states=%lu stages=%lu transforms=%lu lights=%lu same_states=%lu same_stages=%lu",
        p.packets, p.commands, p.command_bytes, p.vertex_bytes, p.prefix_bytes, p.copies, p.growth,
        p.user, p.states, p.stages, p.transforms, p.lights, p.redundant_states, p.redundant_stages);
    packet = {};
}
}
