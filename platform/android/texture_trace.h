// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "../../src/gpu_backend.h"
#include <array>
#include <cstring>
#include <unordered_map>
#include <android/log.h>

namespace AndroidProfile
{
// Opt-in draw diagnostics. Group by color download, independent of Vulkan
// render-pass boundaries. Only counts leave the process.
class TextureTrace
{
    struct Counts
    {
        unsigned draws{}, programmable{}, second{}, dual{}, modulate{}, add{}, multi_uv{};
        unsigned fans{}, tracked{}, repeated{}, different{}, changed_uv{}, multiply{}, additive{}, alpha{}, other{};
        unsigned repeated_multiply{}, repeated_add{}, repeated_alpha{}, repeated_other{};
    } c;
    using Shape = std::array<unsigned, 1 + 8 * 4>;
    struct Hash
    {
        size_t operator()(const Shape &key) const
        {
            size_t h = key[0];
            for (unsigned i = 1; i <= 4 * key[0]; ++i) h = (h ^ key[i]) * 1099511628211ULL;
            return h;
        }
    };
    struct Surface
    {
        const unsigned char *bits;
        std::array<unsigned, 16> uv;
    };
    std::unordered_map<Shape, Surface, Hash> seen;

public:
    // Called after the renderer has validated the vertex span and indices.
    void Observe(const Gpu::Draw &d, const Gpu::State &s, const Gpu::VertexLayout &f,
                 unsigned stages, const bool *bound, const Gpu::Surface *textures, unsigned count)
    {
        ++c.draws;
        if (s.pixel_shader.tokens || s.vertex_shader.tokens) { ++c.programmable; return; }
        if (f.texture_sets > 1) ++c.multi_uv;
        if (stages >= 2)
        {
            ++c.second;
            if (bound[0] && bound[1])
            {
                ++c.dual;
                const Gpu::StageOperation color(s, 1, false, true);
                const unsigned a = color.arg1 & 15, b = color.arg2 & 15;
                if ((a == 2 && b == 1) || (a == 1 && b == 2))
                {
                    if (color.op >= 4 && color.op <= 6) ++c.modulate;
                    if (color.op == 7) ++c.add;
                }
            }
        }
        // D3DBLEND: ZERO=1 ONE=2 SRCCOLOR=3 SRCALPHA=5 INVSRCALPHA=6 DESTCOLOR=9.
        const unsigned src = s.render[19], dst = s.render[20];
        const bool blend = s.render[27] != 0;
        const bool multiply = blend && (src == 9 || dst == 3);
        const bool additive = blend && dst == 2 && (src == 2 || src == 5);
        const bool alpha = blend && src == 5 && dst == 6;
        if (multiply) ++c.multiply;
        else if (additive) ++c.additive;
        else if (alpha) ++c.alpha;
        else if (blend) ++c.other;
        if (d.primitive != Gpu::TriangleFan) return;
        ++c.fans;
        if (!f.transformed || f.clip_space || count < 3 || count > 8 ||
            !bound[0] || !f.texture_sets || f.texture_size[0] != 2) return;
        ++c.tracked;
        Shape shape{};
        shape[0] = count;
        Surface now{textures[0].bits, {}};
        for (unsigned i = 0; i < count; ++i)
        {
            const unsigned at = d.indices ? d.base_vertex + d.indices[i] : d.first_vertex + i;
            const auto *v = d.vertices + size_t(at) * d.stride;
            std::memcpy(&shape[1 + 4*i], v, 16);
            std::memcpy(&now.uv[2*i], v + f.texture[0], 8);
        }
        auto [it, fresh] = seen.emplace(shape, now);
        if (fresh) return;
        ++c.repeated;
        if (it->second.bits != now.bits)
        {
            ++c.different;
            if (it->second.uv != now.uv) ++c.changed_uv;
            if (multiply) ++c.repeated_multiply;
            else if (additive) ++c.repeated_add;
            else if (alpha) ++c.repeated_alpha;
            else ++c.repeated_other;
        }
        it->second = now;
    }

    void Report(unsigned long long serial)
    {
        __android_log_print(ANDROID_LOG_INFO, "Neo98",
            "textures read=%llu draws=%u programmable=%u second=%u dual=%u modulate=%u add=%u multi_uv=%u "
            "fans=%u tracked=%u repeated=%u different=%u changed_uv=%u multiply=%u additive=%u alpha=%u other=%u "
            "repeat_mul=%u repeat_add=%u repeat_alpha=%u repeat_other=%u",
            serial, c.draws, c.programmable, c.second, c.dual, c.modulate, c.add, c.multi_uv,
            c.fans, c.tracked, c.repeated, c.different, c.changed_uv, c.multiply, c.additive, c.alpha, c.other,
            c.repeated_multiply, c.repeated_add, c.repeated_alpha, c.repeated_other);
        seen.clear();
        c = {};
    }
};
}
