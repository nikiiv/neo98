// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
// Only compiled in the Android measurement build. Durations overlap.
#ifdef __ANDROID__
#include <android/log.h>
#endif
#include <atomic>
#include <chrono>
#include <cstdint>

namespace AndroidProfile
{
using Clock = std::chrono::steady_clock;
using Counter = std::atomic<uint64_t>;

struct Timer
{
    Counter ns{}, calls{};

    void Record(uint64_t elapsed)
    {
        ns.fetch_add(elapsed, std::memory_order_relaxed);
        calls.fetch_add(1, std::memory_order_relaxed);
    }
};
struct Scope
{
    Timer &timer;
    Clock::time_point start = Clock::now();
    ~Scope()
    {
        timer.Record(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count());
    }
};

inline Timer draw, vertices, bindings, wait, submit, download, convert, prepare_full, render,
             publish, paint, lock, scale, post, pump, input, audio, device, flip, dp2, translated, pacing;
inline Counter accepted, textured, indexed, blend, primitives, small, pipeline_changes,
               descriptor_changes, uploads, pipelines, descriptors, texture_changes, passes,
               flips, locks, syncs, transformed, depth, api_exits;
inline Counter lists, fans, strips, points, lines, line_strips, same_bindings;
inline Counter distinct_posts, replaced, repeats;
inline Timer decode, restore, stage_copy;
inline Timer pipeline_lookup, record_bindings;
inline Counter bind_commands;
inline Counter full_clears, restored, budget_exits, gate_calls;

// Tag the actual color transfer, including nested callbacks. A HAL Sync
// may find an already current image and perform no transfer at all.
enum class ReadSource { Other, Flip, ReadOnlyLock, WritableLock };
inline thread_local ReadSource source = ReadSource::Other;
struct ReadScope
{
    ReadSource saved = source;
    explicit ReadScope(ReadSource reason) { source = reason; }
    ~ReadScope() { source = saved; }
};
inline Counter flip_reads, readonly_reads, writable_reads, other_reads;

inline void RecordColorRead()
{
    switch (source)
    {
    case ReadSource::Flip: ++flip_reads; break;
    case ReadSource::ReadOnlyLock: ++readonly_reads; break;
    case ReadSource::WritableLock: ++writable_reads; break;
    case ReadSource::Other: ++other_reads; break;
    }
}

// Process-lifetime evidence of paths actually taken, independent of the
// requested settings. Only the scaler runs outside the guest thread.
struct Paths
{
    bool batch{}, strips{}, disjoint{}, fan_sets{}, bindings{}, descriptors{}, compact{}, clear{};
    bool fast_color{}, combined{}, polls{}, deadlines{};
    std::atomic<bool> scale{};
};
inline Paths paths;

#ifdef __ANDROID__
inline void Report()
{
    __android_log_print(ANDROID_LOG_INFO, "Neo98",
        "paths batch=%d strips=%d disjoint=%d fanSets=%d bindings=%d descriptors=%d compactVertices=%d "
        "clearUpload=%d fastColor=%d combinedCopy=%d fastScale=%d alignPolls=%d idleDeadlines=%d",
        paths.batch, paths.strips, paths.disjoint, paths.fan_sets, paths.bindings, paths.descriptors,
        paths.compact, paths.clear, paths.fast_color, paths.combined, paths.scale.load(), paths.polls, paths.deadlines);
    auto report = [](const char *name, Timer &timer) {
        auto calls = timer.calls.exchange(0);
        auto ns = timer.ns.exchange(0);
        if (calls)
            __android_log_print(ANDROID_LOG_INFO, "Neo98", "stage %s n=%llu ns=%llu", name,
                                (unsigned long long)calls, (unsigned long long)ns);
    };
    report("decode", decode);
    report("restore", restore);
    report("stage_copy", stage_copy);
    __android_log_print(ANDROID_LOG_INFO, "Neo98",
        "reuse full_clears=%lu restored=%lu budget_exits=%lu gates=%lu",
        full_clears.exchange(0), restored.exchange(0), budget_exits.exchange(0), gate_calls.exchange(0));
    report("pacing", pacing);
    __android_log_print(ANDROID_LOG_INFO, "Neo98", "snapshot distinct=%lu repeats=%lu replaced=%lu",
                        distinct_posts.exchange(0), repeats.exchange(0), replaced.exchange(0));
    __android_log_print(ANDROID_LOG_INFO, "Neo98",
        "topology lists=%lu fans=%lu strips=%lu points=%lu lines=%lu line_strips=%lu same_bindings=%lu",
        lists.exchange(0), fans.exchange(0), strips.exchange(0), points.exchange(0),
        lines.exchange(0), line_strips.exchange(0), same_bindings.exchange(0));
    report("draw", draw);
    report("vertices", vertices);
    report("bindings", bindings);
    report("pipeline_lookup", pipeline_lookup);
    __android_log_print(ANDROID_LOG_INFO, "Neo98", "binding runs=%lu commands=%lu",
                        record_bindings.calls.load(), bind_commands.exchange(0));
    report("record_bindings", record_bindings);
    report("wait", wait);
    report("submit", submit);
    report("download", download);
    report("convert", convert);
    report("prepare_full", prepare_full);
    report("render", render);
    report("publish", publish);
    report("paint", paint);
    report("lock", lock);
    report("scale", scale);
    report("post", post);
    report("pump", pump);
    report("input", input);
    report("audio", audio);
    report("device", device);
    report("flip", flip);
    report("dp2", dp2);
    report("translated", translated);
    __android_log_print(ANDROID_LOG_INFO, "Neo98",
        "work draws=%lu textured=%lu indexed=%lu blend=%lu primitives=%lu tiny=%lu pipeline_changes=%lu "
        "set_changes=%lu uploads=%lu pipelines=%lu sets=%lu textures=%lu passes=%lu flips=%lu locks=%lu "
        "syncs=%lu rhw=%lu depth=%lu exits=%lu flip_reads=%lu readonly_reads=%lu writable_reads=%lu other_reads=%lu",
        accepted.exchange(0), textured.exchange(0), indexed.exchange(0), blend.exchange(0),
        primitives.exchange(0), small.exchange(0), pipeline_changes.exchange(0), descriptor_changes.exchange(0),
        uploads.exchange(0), pipelines.exchange(0), descriptors.exchange(0), texture_changes.exchange(0),
        passes.exchange(0), flips.exchange(0), locks.exchange(0), syncs.exchange(0), transformed.exchange(0),
        depth.exchange(0), api_exits.exchange(0), flip_reads.exchange(0), readonly_reads.exchange(0),
        writable_reads.exchange(0), other_reads.exchange(0));
}
#endif
}
