// SPDX-License-Identifier: GPL-2.0-or-later
#include "state_slots.h"
#include <cassert>

int main()
{
    using AndroidMachine::StateSlots;
    auto state = [](const char *name, const char *kind, long long time) {
        HostSaveState::Entry entry;
        entry.id = std::to_string(time);
        entry.name = name;
        entry.kind = kind;
        entry.game = "windows";
        entry.time = time;
        entry.usable = true;
        return entry;
    };
    auto a = state("Quick save", "quick", 1);
    auto b = state("Quick save", "quick", 2);
    auto backup = state("Before loading", "auto", 7);
    StateSlots slots;
    slots.Refresh({a, backup, b});
    assert(slots.Times() == "2,1,0,0,0,0,0,0,0,0");
    auto first = state("Slot 1", "manual", 3);
    auto last = state("Slot 10", "manual", 4);
    auto newer = state("Slot 10", "manual", 5);
    newer.usable = false;
    a.current = true;
    slots.Refresh({newer, a, backup, last, b, first});
    assert(slots.Times() == "3,1,0,0,0,0,0,0,0,-5");
    assert(slots.entries[1].id == a.id);
    assert(slots.entries[9].id == newer.id);
    assert(StateSlots::Index("Slot 11") == StateSlots::Count);
    assert(StateSlots::Index("Slot 0") == StateSlots::Count);
    assert(StateSlots::Index("Slot 10") == 9);
    slots.Refresh({});
    assert(slots.Times() == "0,0,0,0,0,0,0,0,0,0");
}
