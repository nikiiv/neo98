// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "../../src/gpu_backend.h"
#include <array>
#include <cmath>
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
        unsigned binds{}, emitted_changes{}, dual_alpha{}, dual_add{}, single_alpha{}, single_add{};
        unsigned draws{}, programmable{}, second{}, dual{}, modulate{}, add{}, multi_uv{};
        unsigned fans{}, tracked{}, repeated{}, different{}, changed_uv{}, multiply{}, additive{}, alpha{}, other{};
        unsigned repeated_multiply{}, repeated_add{}, repeated_alpha{}, repeated_other{};
        unsigned adjacent{}, alpha_add{}, add_alpha{}, add_add{}, switches{}, singles{}, invalid{};
        unsigned long long area{}, fan_area{}, alpha_area{}, add_area{}, dual_area{}, repeat_area{};
    } c;
    // Twice the projected area in screen pixels, before clipping, culling,
    // depth and alpha tests. Only XYZRHW triangles have window coordinates.
    static unsigned long long Area(const Gpu::Draw &d, unsigned count, unsigned &invalid)
    {
        if (d.primitive != Gpu::TriangleFan && d.primitive != Gpu::TriangleStrip &&
            d.primitive != Gpu::TriangleList) return 0;
        auto xy = [&](unsigned i) {
            const unsigned at = d.indices ? d.base_vertex + d.indices[i] : d.first_vertex + i;
            std::array<float, 2> p;
            std::memcpy(p.data(), d.vertices + size_t(at) * d.stride, sizeof(float) * 2);
            return p;
        };
        double sum = 0;
        for (unsigned i = 2; i < count; i += d.primitive == Gpu::TriangleList ? 3 : 1)
        {
            auto a = xy(d.primitive == Gpu::TriangleFan ? 0 : i - 2), b = xy(i - 1), v = xy(i);
            sum += std::abs((b[0] - a[0]) * (v[1] - a[1]) - (b[1] - a[1]) * (v[0] - a[0]));
        }
        if (!std::isfinite(sum) || sum > 1e12) { ++invalid; return 0; }
        return static_cast<unsigned long long>(sum + .5);
    }
    unsigned previous_blend{};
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
        unsigned draw, blend;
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
        const unsigned kind = alpha ? 1 : additive ? 2 : 0;
        if (previous_blend && kind && previous_blend != kind) ++c.switches;
        previous_blend = kind;
        const auto area = f.transformed && !f.clip_space ? Area(d, count, c.invalid) : 0;
        c.area += area;
        if (alpha) c.alpha_area += area;
        if (additive) c.add_area += area;
        if (stages >= 2 && bound[0] && bound[1]) c.dual_area += area;
        if (d.primitive != Gpu::TriangleFan) return;
        c.fan_area += area;
        if (stages >= 2 && alpha) ++c.dual_alpha;
        if (stages >= 2 && additive) ++c.dual_add;
        if (stages == 1 && alpha) ++c.single_alpha;
        if (stages == 1 && additive) ++c.single_add;
        if (stages == 1) ++c.singles;
        ++c.fans;
        if (!f.transformed || f.clip_space || count < 3 || count > 8 ||
            !bound[0] || !f.texture_sets || f.texture_size[0] != 2) return;
        ++c.tracked;
        Shape shape{};
        shape[0] = count;
        Surface now{textures[0].bits, {}, c.draws, kind};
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
            c.repeat_area += area;
            if (it->second.draw + 1 == c.draws)
            {
                ++c.adjacent;
                if (it->second.blend == 1 && additive) ++c.alpha_add;
                if (it->second.blend == 2 && alpha) ++c.add_alpha;
                if (it->second.blend == 2 && additive) ++c.add_add;
            }
            if (it->second.uv != now.uv) ++c.changed_uv;
            if (multiply) ++c.repeated_multiply;
            else if (additive) ++c.repeated_add;
            else if (alpha) ++c.repeated_alpha;
            else ++c.repeated_other;
        }
        it->second = now;
    }

    void Binding(bool changed)
    {
        if (!c.binds || changed) ++c.emitted_changes;
        ++c.binds;
    }

    void Report(unsigned long long serial)
    {
        __android_log_print(ANDROID_LOG_INFO, "Neo98",
            "textures read=%llu draws=%u programmable=%u second=%u dual=%u modulate=%u add=%u multi_uv=%u "
            "fans=%u tracked=%u repeated=%u different=%u changed_uv=%u multiply=%u additive=%u alpha=%u other=%u "
            "adjacent=%u alpha_add=%u add_alpha=%u add_add=%u switches=%u singles=%u invalid=%u "
            "area=%llu fan_area=%llu alpha_area=%llu add_area=%llu dual_area=%llu repeat_area=%llu "
            "dual_alpha=%u dual_add=%u single_alpha=%u single_add=%u binds=%u emitted_changes=%u "
            "repeat_mul=%u repeat_add=%u repeat_alpha=%u repeat_other=%u",
            serial, c.draws, c.programmable, c.second, c.dual, c.modulate, c.add, c.multi_uv,
            c.fans, c.tracked, c.repeated, c.different, c.changed_uv, c.multiply, c.additive, c.alpha, c.other,
            c.adjacent, c.alpha_add, c.add_alpha, c.add_add, c.switches, c.singles, c.invalid,
            c.area, c.fan_area, c.alpha_area, c.add_area, c.dual_area, c.repeat_area,
            c.dual_alpha, c.dual_add, c.single_alpha, c.single_add, c.binds, c.emitted_changes,
            c.repeated_multiply, c.repeated_add, c.repeated_alpha, c.repeated_other);
        previous_blend = 0;
        seen.clear();
        c = {};
    }
};
}
