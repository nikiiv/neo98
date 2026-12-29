// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "../../tools/host_vulkan.h"
#include <chrono>
#include <string>

namespace AndroidMachine
{
struct SystemOptions
{
    HostVulkan::Options video;
    bool fast_scale = true, align_polls = true, idle_deadlines = true;
    bool shared_exits = true, short_blocks = false;
    bool fps = false, high_resolution = false, cache = true;

    void Read(const std::string &keys)
    {
        const std::string system = " " + keys + " ";
        auto enabled = [&](const char *key) { return system.find(std::string(" ") + key + " ") != std::string::npos; };
        video.batch = enabled("batch");
        video.strips = enabled("strips");
        video.disjoint = enabled("disjoint");
        video.fan_sets = enabled("fanSets");
        video.bindings = enabled("bindings");
        video.descriptors = enabled("descriptors");
        video.compact_vertices = enabled("compactVertices");
        video.clear = enabled("clearUpload");
        video.fast_color = enabled("fastColor");
        video.combined_copy = enabled("combinedCopy");
        fast_scale = enabled("fastScale");
        align_polls = enabled("alignPolls");
        idle_deadlines = enabled("idleDeadlines");
        shared_exits = enabled("sharedExits");
        short_blocks = enabled("shortBlocks");
        fps = enabled("fps");
        high_resolution = enabled("desktop1280");
        cache = enabled("pipelineCache");
    }

    std::string Desktop(const std::string &requested, bool safe) const
    {
        if (safe) return {};
        if (!requested.empty() && requested != "1280x1024") return requested;
        return high_resolution ? "1280x1024" : "";
    }

    template<class App> unsigned IdleDelay(App &app) const
    {
        return idle_deadlines ? app.IdleMicroseconds(2000) : (app.SystemRunnable() ? 0 : 2000);
    }

    // Relative to the next regular poll. Direct primary writes may never
    // signal a flip, so defer an expected present by at most half a tick.
    static constexpr auto PollInterval = std::chrono::milliseconds(16);
    struct Poll { bool ready, due; };

    Poll DisplayPoll(std::chrono::steady_clock::duration lateness, bool exclusive,
                     bool changed, bool expected, bool redraw) const
    {
        const bool align = align_polls && exclusive;
        const bool ready = align && changed;
        const bool waiting = align && expected && !redraw;
        const auto half = PollInterval / 2;
        const auto threshold = ready ? -half : waiting ? half : std::chrono::milliseconds(0);
        return {ready, lateness >= threshold};
    }
};
}
