// SPDX-License-Identifier: GPL-2.0-or-later
#include "desktop_scale.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

using ScaleFunction = void (*)(uint32_t *, int, int, int, const unsigned char *, int, int, bool);

[[gnu::noinline]] void Reference(uint32_t *output, int stride, int width, int height,
                                 const unsigned char *pixels, int sw, int sh, bool)
{
    for (int y = 0; y < height; ++y)
    {
        auto src = pixels + (y * sh / height) * sw * 4;
        for (int x = 0; x < width; ++x)
            output[x] = AndroidFrames::Pixel(src + (x * sw / width) * 4);
        output += stride;
    }
}

using Clock = std::chrono::steady_clock;
// Keep the input dynamic so the compiler cannot specialize Scale for a
// constant aspect ratio. Include allocation, row padding and channel swap.
int main()
{
    for (int sw : {640, 800, 1024, 1280})
    {
        int sh = sw == 1280 ? 1024 : sw * 3 / 4;
        int h = 1848, w = h * sw / sh, pitch = 2976;
        std::vector<unsigned char> image(sw * sh * 4);
        for (size_t i = 0; i < image.size(); ++i)
            image[i] = (i * 193u) ^ (i >> 7);
        std::vector<uint32_t> a(size_t(pitch) * h, 0x66ccff), b(a);
        std::vector<double> times[2];
        for (int i = -10; i < 80; ++i)
        {
            // Alternate order to distribute frequency drift.
            for (int k = 0; k < 2; ++k)
            {
                bool control = (i + k) & 1;
                auto start = Clock::now();
                ScaleFunction scale = control ? Reference : AndroidFrames::Scale;
                scale((control ? a : b).data(), pitch, w, h, image.data(), sw, sh, false);
                auto elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
                if (i >= 0) times[control].push_back(elapsed);
            }
        }
        if (a != b)
        {
            fprintf(stderr, "Output mismatch for width %d\n", sw);
            return 1;
        }
        for (auto &t : times) std::sort(t.begin(), t.end());
        printf("width=%d old=%.3f new=%.3f p95_old=%.3f p95_new=%.3f\n", sw, times[1][39], times[0][39],
               times[1][75], times[0][75]);
    }
}
