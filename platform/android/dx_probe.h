// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstdint>
#include <ctime>
#include <signal.h>

namespace DxProbe
{
struct Session
{
    explicit Session(bool enable);
    ~Session();
    struct sigaction old{};
    timer_t timer{};
    bool armed = false;
    unsigned consumed = 0;
    uint64_t last = 0;
    void Report();
};
void Unload(unsigned base);
void Dispatcher(uintptr_t begin, uintptr_t end);
void Image(const char *name, unsigned base, unsigned size);
using Word = unsigned (*)(unsigned);
void Method(unsigned pc, unsigned sp, Word read);
struct Packet
{
    uint64_t packets, commands, command_bytes, vertex_bytes, prefix_bytes, copies, growth;
    uint64_t user, states, stages, transforms, lights, redundant_states, redundant_stages;
};
inline Packet packet{};
}
