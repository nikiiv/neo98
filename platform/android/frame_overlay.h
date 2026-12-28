// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace AndroidFrames
{
struct Rates
{
    unsigned posts, direct_draw;
};

inline unsigned PerSecond(unsigned count, long milliseconds)
{
    if (milliseconds <= 0) return 0;
    return unsigned((1000ULL * count + milliseconds / 2) / milliseconds);
}

// Draw only in the locked RGBA window. The guest can read its primary
// surface back, so putting the overlay there would leak it into the game.
inline void Draw(uint32_t *pixels, int stride, int left, int top, int width, int height, Rates rates)
{
    // Three columns per character, five rows from top to bottom.
    static constexpr unsigned char glyphs[][5] = {
        {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7}, {5,5,7,1,1},
        {7,4,7,1,7}, {7,4,7,5,7}, {7,1,1,2,2}, {7,5,7,5,7}, {7,5,7,1,7},
        {7,4,6,4,4}, {7,5,7,4,4}, {7,4,7,1,7}, // FPS
        {6,5,5,5,6}, {5,5,2,5,5}, {0,0,0,0,0}  // DX and space
    };
    static constexpr char alphabet[] = "0123456789FPSDX ";
    char text[sizeof "FPS 999 DX 999"];
    std::snprintf(text, sizeof text, "FPS %3u DX %3u",
                  std::min(rates.posts, 999u), std::min(rates.direct_draw, 999u));
    const int scale = std::max(1, std::min(width, height) / 240);
    const int box_width = (4 * int(sizeof text - 1) + 1) * scale;
    const int box_height = 7 * scale;
    const int x = left + 2 * scale, y = top + height / 24;
    if (x + box_width > left + width || y + box_height > top + height) return;
    for (int row = 0; row < box_height; ++row)
        std::fill_n(pixels + (y + row) * stride + x, box_width, 0xff161616u);
    int pen = x + scale;
    for (const char *c = text; *c; ++c)
    {
        const auto glyph = std::strchr(alphabet, *c) - alphabet;
        for (int row = 0; row < 5; ++row)
            for (int col = 0; col < 3; ++col)
                if (glyphs[glyph][row] & (4 >> col))
                    for (int line = 0; line < scale; ++line)
                        std::fill_n(pixels + (y + (row + 1) * scale + line) * stride + pen + col * scale,
                                    scale, 0xff8affccu);
        pen += 4 * scale;
    }
}
}
