// SPDX-License-Identifier: GPL-2.0-or-later
#include "../platform/android/desktop_scale.h"
#include <cassert>
#include <cmath>

int main()
{
    using AndroidFrames::Scale;
    // Two diagonally opposite black pixels. The center mixes all four,
    // corners are exact, and padding stays outside the picture.
    unsigned char tile[] = {0,0,0,0, 0,0,255,0, 255,0,0,0, 0,0,0,0};
    uint32_t frame[12]{};
    Scale(frame, 4, 3, 3, tile, 2, 2, true);
    assert(frame[0] == 0xff000000 && frame[2] == 0xff0000ff);
    assert(frame[8] == 0xffff0000 && frame[10] == 0xff000000);
    assert(frame[5] == 0xff400040 && frame[1] == 0xff000080);
    assert(frame[3] == 0 && frame[7] == 0 && frame[11] == 0);

    // Every one-pixel stroke at the S9's 77/32 ratio should have the same
    // total weight. Nearest sampling instead replicates it twice or thrice.
    unsigned char line[32 * 4]{};
    uint32_t result[77];
    for (int i = 0; i < 32; ++i)
    {
        line[4 * i + 1] = 255;
        Scale(result, 77, 77, 1, line, 32, 1, true);
        int weight = 0;
        for (auto pixel : result) weight += (pixel >> 8) & 255;
        assert(std::abs(weight - 255 * 77.0 / 32) <= 1);
        line[4 * i + 1] = 0;
    }

    // Integer zoom, fullscreen games and smaller windows keep point samples.
    uint32_t zoom[16];
    Scale(zoom, 4, 4, 4, tile, 2, 2, true);
    assert(zoom[1] == frame[0] && zoom[2] == frame[2] && zoom[8] == frame[8]);
    Scale(frame, 4, 3, 3, tile, 2, 2, false);
    assert(frame[5] == 0xff000000 && frame[2] == 0xff0000ff);
    Scale(frame, 4, 1, 1, tile, 2, 2, true);
    assert(frame[0] == 0xff000000);
}
