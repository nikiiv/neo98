// SPDX-License-Identifier: GPL-2.0-or-later
// Native offscreen Vulkan throughput. No guest, compositor or refresh cap.
#include "../../src/gpu_backend.h"
#include "../../tools/host_vulkan.h"
#include <algorithm>
#ifdef __ANDROID__
#include <android/log.h>
// Resolve the optional reporter only when linked to the timed variant.
namespace AndroidProfile { void Report() __attribute__((weak)); }
// Also link against pre-batching control libraries.
namespace HostVulkan
{
unsigned long long MergedDraws() __attribute__((weak));
Gpu::Backend *InstallWithCache(const char *, bool) __attribute__((weak));
PipelineStatistics PipelineCounters() __attribute__((weak));
unsigned long long SavePipelineCache() __attribute__((weak));
}
#endif
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace
{
using Clock = std::chrono::steady_clock;
struct Vertex { float x, y, z, rhw; unsigned color; float u, v; };

enum class Layout { None, Small, Spread, Stacked };
enum class Flyby { None, Indexed, FixedTexture, Batched };
struct Layers
{
    Layout layout = Layout::None;
    bool blend = false;
    Flyby flyby = Flyby::None;
    int maps = 0;
};

void Run(Gpu::Backend &gpu, int w, int h, int calls, int group, int area, bool mixed = false,
         bool writable = false, bool clear_first = false, bool packet = false, bool compact = false,
         bool dense = false, Layers layers = {}, bool particles = false)
{
    std::vector<unsigned short> image(size_t(w) * h);
    Gpu::Surface target;
    target.bits = reinterpret_cast<unsigned char *>(image.data());
    target.width = w;
    target.height = h;
    target.pitch = w * 2;
    target.bit_count = 16;
    const bool flyby = layers.flyby != Flyby::None;
    target.r_mask = particles || flyby ? 0x7c00 : 0xf800;
    target.g_mask = particles || flyby ? 0x3e0 : 0x7e0;
    target.b_mask = 31;
    Gpu::State state;
    state.viewport_width = w;
    state.viewport_height = h;
    state.render[22] = 1;
    state.render[26] = 1;
    state.render[19] = 5;
    state.render[20] = particles ? 2 : 6;
    state.stage[0][1] = 4;
    state.stage[0][2] = 2;
    state.stage[0][3] = 0;
    state.stage[0][4] = 2;
    state.stage[0][5] = 0;
    state.stage[1][1] = 1;
    state.stage[1][4] = 1;
    std::vector<unsigned> atlas(16 * 64 * 64);
    for (unsigned i = 0; i < atlas.size(); ++i)
        atlas[i] = 0xff000000 | ((i * 7333u) & 0xffffff);
    // Identical texels across two different bindings isolate descriptor changes.
    if (flyby) std::copy_n(atlas.begin(), 4096, atlas.begin() + 4096);
    Gpu::Surface texture;
    texture.width = texture.height = 64;
    texture.pitch = 256;
    texture.bit_count = 32;
    texture.r_mask = 0xff0000;
    texture.g_mask = 0xff00;
    texture.b_mask = 255;
    texture.owner = 1;
    texture.generation = 1;
    Gpu::Draw draw;
    draw.primitive = Gpu::TriangleList;
    draw.fvf = 0x144;
    draw.stride = sizeof(Vertex);
    draw.vertex_count = 6;
    draw.primitive_count = 2;
    // EXP-015: replay successive draws from one DP2-style vertex buffer.
    // Isolate only the host copy and draw range. No FEX or guest page walk.
    std::vector<Vertex> source(packet ? calls * 9 : 0), scratch(source.size());
    std::vector<double> samples;
    unsigned checksum = 0;
    auto merged = [] { return HostVulkan::MergedDraws ? HostVulkan::MergedDraws() : 0ull; };
    auto initial = HostVulkan::Counters();
    auto initial_merged = merged();
    for (int frame = -15; frame < 60; ++frame)
    {
        if (frame == 0)
        {
#ifdef __ANDROID__
            if (AndroidProfile::Report) AndroidProfile::Report();
#endif
            initial = HostVulkan::Counters();
            initial_merged = merged();
        }
        auto start = Clock::now();
        bool begun = clear_first ? gpu.BeginColorClear(target, nullptr) : gpu.Begin(target, nullptr);
        if (!begun) std::abort();
        gpu.Clear(1, 0xff183c45, 1, 0, nullptr, 0, state);
        unsigned cursor = 0;
        for (int i = 0; i < calls; ++i)
        {
            // EXP-031. Disjoint tiles keep per-pixel pass order identical.
            const int pass = (i / group) % 2;
            const int tile_index = (i / (2 * group)) * group + i % group;
            if (!(i % group) && (layers.flyby != Flyby::FixedTexture || !i))
            {
                texture.handle = 1 + (flyby ? pass : (i / group) % 16);
                texture.bits = reinterpret_cast<unsigned char *>(atlas.data() + (texture.handle - 1) * 4096);
                gpu.SetTexture(0, &texture);
            }
            // EXP-004: 568 calls, 779 primitives, 312 with blend enabled.
            // Keep the command sequence deterministic when increasing fill.
            state.render[27] = mixed ? i % 142 < 78 : (i / 8) % 2;
            float x = float((i * 97 + frame + 15) % (w - area));
            float y = float((i * 53 + frame + 15) % (h - area));
            if (flyby)
            {
                x = float(64 * (tile_index % 20) + 4);
                y = float(80 * (tile_index / 20) + 4);
                state.render[27] = 1;
                state.render[20] = pass ? 6 : 2;
                if (layers.maps)
                {
                    // Independent alpha fans alternate light maps. Keep the
                    // single-stage additive pass and its descriptor fixed.
                    state.stage[1][1] = pass ? 7 : 1;
                    state.stage[1][2] = state.stage[1][5] = 1;
                    state.stage[1][3] = 2;
                    state.stage[1][4] = pass ? 2 : 1;
                    state.stage[2][1] = 1;
                    if (pass)
                    {
                        Gpu::Surface map = texture;
                        map.handle = 3 + tile_index % layers.maps;
                        map.bits = reinterpret_cast<unsigned char *>(atlas.data() + (map.handle - 1) * 4096);
                        gpu.SetTexture(1, &map);
                    }
                }
            }
            float r = x + area, b = y + area;
            // EXP-022: keep 32 final fans and their texture groups fixed.
            // Change only the destination rectangles or their blend enable.
            const bool overlay = layers.layout != Layout::None && i >= calls - 32;
            if (overlay && layers.layout != Layout::Small)
            {
                const int tile = layers.layout == Layout::Spread ? i % 4 : 0;
                x = float((tile % 2) * (w / 2));
                y = float((tile / 2) * (h / 2));
                r = x + w / 2;
                b = y + h / 2;
            }
            unsigned c = 0x8040ffff | ((i * 17u) & 0xff0000);
            // Repeated identical layers would converge to the opaque RGB565
            // result after quantization. Give every overlay a different tint.
            if (overlay) c = 0x80000000u | ((i * 0x9e3779u) & 0xffffffu);
            if (flyby) c = pass ? 0x8040ff80 : 0x80ff4080;
            const Vertex geometry[] = {
                {x,y,.2f,1,c,0,0}, {r,y,.2f,1,c,1,0}, {x,b,.2f,1,c,0,1},
                {x,b,.2f,1,c,0,1}, {r,y,.2f,1,c,1,0}, {r,b,.2f,1,c,1,1},
                {x,y,.2f,1,c,0,0}, {r,y,.2f,1,c,1,0}, {r,b,.2f,1,c,1,1}};
            const unsigned short order[] = {0, 1, 2};
            if (mixed)
            {
                int phase = (i * 73) % 568;
                draw.primitive_count = 1 + (phase >= 381) + (phase >= 544);
                draw.vertex_count = draw.primitive_count * 3;
                draw.index_count = i == 0 ? 3 : 0;
                draw.indices = i == 0 ? order : nullptr;
            }
            // EXP-019. Fixed star field, then small fans with increasing
            // blend pressure. Periodic indexed draws interrupt compatible runs.
            const Vertex fan[] = {geometry[0], geometry[1], geometry[5], geometry[2]};
            draw.vertices = reinterpret_cast<const unsigned char *>(geometry);
            const Vertex strip[] = {geometry[0], geometry[1], geometry[2], geometry[5]};
            const unsigned short identity[] = {0, 1, 2, 3};
            if (flyby)
            {
                draw.primitive = Gpu::TriangleFan;
                draw.vertex_count = 4;
                draw.vertices = reinterpret_cast<const unsigned char *>(fan);
                draw.indices = layers.flyby == Flyby::Batched ? nullptr : identity;
                draw.index_count = draw.indices ? 4 : 0;
            }
            if (particles)
            {
                state.render[27] = 1;
                draw.primitive = Gpu::TriangleStrip;
                draw.vertex_count = 4;
                draw.vertices = reinterpret_cast<const unsigned char *>(strip);
            }
            if (dense)
            {
                const bool line = i < 165;
                const bool star = i < 219;
                const bool indexed = !star && !overlay && i % 127 == 0;
                state.render[27] = overlay ? layers.blend : i >= 268;
                draw.primitive = line ? Gpu::LineList : star ? Gpu::PointList : Gpu::TriangleFan;
                draw.primitive_count = overlay ? 2 : 1 + (!star && !indexed && (i * 13) % 25 < 12);
                draw.vertex_count = line ? 2 : star ? 1 : draw.primitive_count + 2;
                draw.indices = indexed ? order : nullptr;
                draw.index_count = indexed ? 3 : 0;
                draw.vertices = reinterpret_cast<const unsigned char *>(fan);
            }
            if (packet)
            {
                const unsigned count = draw.vertex_count;
                memcpy(source.data() + cursor, geometry, count * sizeof(Vertex));
                const unsigned first = compact && !draw.indices ? cursor : 0;
                draw.first_vertex = cursor - first;
                draw.vertex_count = draw.first_vertex + count;
                memcpy(scratch.data(), source.data() + first, draw.vertex_count * sizeof(Vertex));
                draw.vertices = reinterpret_cast<const unsigned char *>(scratch.data());
                cursor += count;
            }
            gpu.Draw(draw, state);
        }
        gpu.End();
        // A writable lock must expose current bytes and permit changes before
        // the next Begin, even if the guest ends up writing nothing.
        gpu.Sync(target, writable);
        if (frame >= 0)
            samples.push_back(std::chrono::duration<double, std::milli>(Clock::now() - start).count());
    }
    auto final = HostVulkan::Counters();
    auto commands = final.draws - initial.draws;
    if (!commands || commands + (merged() - initial_merged) != samples.size() * calls ||
        final.readbacks - initial.readbacks != samples.size()) std::abort();
    unsigned changed = 0;
    for (auto pixel : image)
    {
        checksum = (checksum ^ pixel) * 16777619u;
        if (pixel != image[0]) ++changed;
    }
    if (changed < 128) std::abort();
    if (layers.layout != Layout::None)
    {
        if (commands % samples.size()) std::abort();
        const char *name = layers.layout == Layout::Small ? "small" :
                           layers.layout == Layout::Spread ? "spread" : "stacked";
        printf("layers=%s alpha=%d ", name, int(layers.blend));
    }
    if (flyby)
    {
        if (commands % samples.size()) std::abort();
        const char *name = layers.flyby == Flyby::Batched ? "batched" :
                           layers.flyby == Flyby::Indexed ? "indexed" : "fixed";
        printf("flyby=%s ", name);
        if (layers.maps) printf("maps=%d ", layers.maps);
    }
    std::sort(samples.begin(), samples.end());
    printf("width=%d height=%d calls=%d group=%d side=%d median=%.3f p95=%.3f pixels=%u checksum=%08x commands=%llu\n",
           w, h, calls, group, area, (samples[29] + samples[30]) / 2, samples[56], changed, checksum, commands / samples.size());
    fflush(stdout);
#ifdef __ANDROID__
    if (AndroidProfile::Report) AndroidProfile::Report();
#endif
    if (layers.maps) gpu.SetTexture(1, nullptr);
    gpu.Release(target.bits, image.size() * 2);
    gpu.Release(reinterpret_cast<unsigned char *>(atlas.data()), atlas.size() * 4);
}
}

int main(int argc, char **argv)
{
#ifdef __ANDROID__
    __android_log_set_logger(__android_log_stderr_logger);
#endif
    if (argc == 3 && !strcmp(argv[1], "pipeline"))
    {
        if (!HostVulkan::InstallWithCache || !HostVulkan::SavePipelineCache || !HostVulkan::PipelineCounters)
            return 2;
        auto gpu = HostVulkan::InstallWithCache(argv[2], true);
        if (!gpu) return 1;
        Run(*gpu, 1280, 1024, 480, 1, 3, false, true, true, false, false, false,
            {Layout::None, false, Flyby::Batched});
        auto info = HostVulkan::PipelineCounters();
        auto saved = HostVulkan::SavePipelineCache();
        printf("loaded=%llu created=%llu valid=%llu hits=%llu create_ns=%llu load_ns=%llu saved=%llu\n",
               info.loaded, info.created, info.valid, info.hits, info.create_ns, info.load_ns, saved);
        return HostVulkan::SavePipelineCache() ? 1 : 0;
    }
    auto gpu = HostVulkan::Install();
    if (!gpu) return 1;
    puts(gpu->Name());
    const bool target_only = argc > 1 && !strcmp(argv[argc - 1], "--1280");
    if (target_only) --argc;
    if (argc == 3 && !strcmp(argv[1], "fan-sets"))
    {
        const int trial = std::atoi(argv[2]);
        for (auto mode : {Flyby::Indexed, Flyby::Batched})
            for (int size : {3, 48})
                for (int i = 0; i < 2; ++i)
                    Run(*gpu, 1280, 1024, 480, 1, size, false, true, true, false, false, false,
                        {Layout::None, false, mode, 1 + (trial + i) % 2});
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "flyby"))
    {
        const int trial = std::atoi(argv[2]);
        if (trial < 0 || trial > 2) return 2;
        constexpr Flyby modes[] = {Flyby::Indexed, Flyby::FixedTexture, Flyby::Batched};
        for (int pair = 0; pair < 3; ++pair)
            for (int size = 0; size < 2; ++size)
                for (int order = 0; order < 2; ++order)
                    Run(*gpu, 1280, 1024, 480, (order + trial) % 2 ? 240 : 1,
                        (size + trial) % 2 ? 48 : 3, false, true, true, false, false, false,
                        {Layout::None, false, modes[(pair + trial) % 3]});
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "particles"))
    {
        // EXP-030. Hold additive strip count fixed. Group 1 prevents merging.
        for (int group : {1, 16, 64})
            for (int side : {24, 96})
                Run(*gpu, 1280, 1024, 1000, group, side, false, true, true, false, false, false, {}, true);
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "coverage"))
    {
        // Rotate pairs between fresh processes and reverse blend order.
        const int trial = std::atoi(argv[2]);
        constexpr Layout layouts[] = {Layout::Small, Layout::Spread, Layout::Stacked};
        if (trial < 0 || trial > 2) return 2;
        for (int pair = 0; pair < 3; ++pair)
            for (int arm = 0; arm < 2; ++arm)
                Run(*gpu, 1280, 1024, 1280, 16, 24, false, true, true, false, false, true,
                    {layouts[(pair + trial) % 3], bool((trial + arm) % 2)});
        return 0;
    }
    bool dense = argc == 2 && !strcmp(argv[1], "dense");
    bool compact = argc == 2 && !strcmp(argv[1], "compact");
    bool packet = compact || (argc == 2 && !strcmp(argv[1], "prefix"));
    bool clear_first = packet || (argc == 2 && !strcmp(argv[1], "clear"));
    bool writable = clear_first || (argc == 2 && !strcmp(argv[1], "writable"));
    bool mixed = writable || (argc == 2 && !strcmp(argv[1], "mixed"));
    if (argc != 1 && !mixed && !dense) return 2;
    for (int width : {640, 800, 1024, 1280})
    {
        if (target_only && width != 1280) continue;
        int height = width == 1280 ? 1024 : width * 3 / 4;
        if (dense)
        {
            for (int calls : {550, 850, 1250, 2000})
                for (int side : {24, 96})
                    Run(*gpu, width, height, calls, 64, side, false, true, true, false, false, true);
            continue;
        }
        if (mixed)
        {
            for (int calls : {568, 820, 1300})
                for (int side : {24, 96})
                    Run(*gpu, width, height, calls, (calls + 3) / 4, side, true, writable, clear_first, packet, compact);
            continue;
        }
        for (int calls : {1, 560, 820, 1300})
            Run(*gpu, width, height, calls, 4, 24);
        Run(*gpu, width, height, 820, 1, 24);
        Run(*gpu, width, height, 820, 4, 96);
    }
}
