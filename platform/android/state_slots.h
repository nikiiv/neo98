// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "../../tools/host_savestate.h"
#include <algorithm>
#include <array>

namespace AndroidMachine
{
// Use the shared store's atomic directory commit. Slot names are private
// to the Android lab. Old quick saves keep their original names and IDs.
struct StateSlots
{
    static constexpr unsigned Count = 10;
    static std::string Name(unsigned index) { return "Slot " + std::to_string(index + 1); }
    std::array<HostSaveState::Entry, Count> entries{};

    static unsigned Index(const std::string &name)
    {
        for (unsigned i = 0; i < Count; ++i)
            if (Name(i) == name) return i;
        return Count;
    }

    // The shared store has committed the new directory. Retire only
    // the previous named slot, never an imported quick save.
    bool RetirePrevious(const std::string &folder, const std::string &name) const
    {
        const auto i = Index(name);
        if (i == Count || entries[i].kind != "manual" || entries[i].name != name) return true;
        const auto current = HostSaveState::Current(folder);
        HostSaveState::Info info;
        std::string error;
        return !current.empty() && current != entries[i].id &&
               HostSaveState::ReadInfo(HostSaveState::StateFolder(folder, current), info) &&
               info.name == name && info.complete && info.kind == "manual" &&
               HostSaveState::Delete(folder, entries[i].id, error);
    }

    void Refresh(std::vector<HostSaveState::Entry> states)
    {
        entries = {};
        // Store order follows parentage, not save time.
        std::sort(states.begin(), states.end(), [](const auto &a, const auto &b) {
            return a.time != b.time ? a.time > b.time : a.id > b.id;
        });
        unsigned legacy = 0;
        for (auto &state : states)
        {
            if (state.game != "windows" || (state.kind != "manual" && state.kind != "quick")) continue;
            unsigned slot = Index(state.name);
            if (slot == Count)
            {
                // Reserve the same row even if a named save now covers it.
                if (legacy >= Count) continue;
                slot = legacy++;
                if (!entries[slot].id.empty()) continue;
            }
            else if (entries[slot].name == state.name) continue;
            entries[slot] = std::move(state);
        }
    }

    // One signed Unix time per slot. Zero means empty, negative unavailable.
    std::string Times() const
    {
        std::string out;
        for (const auto &entry : entries)
        {
            if (!out.empty()) out += ',';
            out += std::to_string(entry.usable ? entry.time : -entry.time);
        }
        return out;
    }
};
}
