// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstdint>
#include <vector>

namespace AndroidFrames
{
// A destination pixel covers at most two source cells per axis during
// enlargement. Only blend where its footprint straddles a pixel boundary.
// Integer scales and the interiors of bitmap strokes stay exact.
struct Coverage
{
    int index;
    unsigned next;

    Coverage(int position, int source, int target)
    {
        int start = position * source;
        index = start / target;
        int overlap = start % target + source - target;
        next = overlap > 0 ? unsigned((overlap * 256 + source / 2) / source) : 0;
    }
};

inline uint32_t Blend(uint32_t a, uint32_t b, unsigned weight)
{
    // Red and blue each have a spare byte for the fractional part.
    constexpr uint32_t rb = 0xff00ff, g = 0x00ff00;
    unsigned other = 256 - weight;
    auto red_blue = (a & rb) * other + (b & rb) * weight + 0x800080;
    auto green = (a & g) * other + (b & g) * weight + 0x008000;
    return ((red_blue >> 8) & rb) | ((green >> 8) & g);
}

inline uint32_t Pixel(const unsigned char *p)
{
    return 0xff000000u | unsigned(p[0]) << 16 | unsigned(p[1]) << 8 | p[2];
}

// The guest publishes BGRA. Android owns the destination RGBA buffer.
inline void Scale(uint32_t *output, int stride, int width, int height,
                  const unsigned char *pixels, int sw, int sh, bool desktop)
{
    if (width <= 0 || height <= 0 || sw <= 0 || sh <= 0) return;
    if (!desktop || width < sw || height < sh || (width % sw == 0 && height % sh == 0))
    {
        for (int y = 0; y < height; ++y)
        {
            auto src = pixels + (y * sh / height) * sw * 4;
            for (int x = 0; x < width; ++x)
                output[x] = Pixel(src + x * sw / width * 4);
            output += stride;
        }
        return;
    }

    std::vector<Coverage> columns;
    columns.reserve(width);
    for (int x = 0; x < width; ++x) columns.emplace_back(x, sw, width);
    for (int y = 0; y < height; ++y)
    {
        Coverage row(y, sh, height);
        auto top = pixels + row.index * sw * 4;
        for (int x = 0; x < width; ++x)
        {
            const auto &column = columns[x];
            auto sample = [&](const unsigned char *line) {
                auto p = line + column.index * 4;
                auto color = Pixel(p);
                return column.next ? Blend(color, Pixel(p + 4), column.next) : color;
            };
            auto color = sample(top);
            if (row.next) color = Blend(color, sample(top + sw * 4), row.next);
            output[x] = color | 0xff000000u;
        }
        output += stride;
    }
}
}
