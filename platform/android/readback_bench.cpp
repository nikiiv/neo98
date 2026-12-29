// SPDX-License-Identifier: GPL-2.0-or-later
// EXP-038. Compare the complete CPU work after a dithered RGBA readback.
// Build with the control revision's header on the include path (PROFILING.md).
#define HostSurfacePixels ControlPixels
#include "control_pixels.h"
#undef HostSurfacePixels
#include "../../tools/host_surface_pixels.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

namespace
{
constexpr int width = 1280, height = 1024, count = width * height;
struct Picture
{
    std::vector<unsigned> full = std::vector<unsigned>(count);
    std::vector<unsigned short> guest = std::vector<unsigned short>(count), written = guest;
};

using Clock = std::chrono::steady_clock;
double Convert(bool fused, const unsigned *in, Picture &out)
{
    Gpu::Surface s;
    s.width = width;
    s.height = height;
    s.pitch = width * 2;
    s.bit_count = 16;
    s.r_mask = 0x7c00;
    s.g_mask = 0x3e0;
    s.b_mask = 0x1f;
    s.bits = reinterpret_cast<unsigned char *>(out.guest.data());
    const auto start = Clock::now();
    if (fused)
        HostSurfacePixels::FromBgraDithered(s, in, true, {out.full.data(), out.written.data()});
    else
    {
        ControlPixels::FromBgraDithered(s, in, true);
        std::memcpy(out.full.data(), in, count * 4);
        for (int y = 0; y < height; ++y)
            std::memcpy(out.written.data() + y * width, s.bits + y * s.pitch, width * 2);
    }
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

double Median(std::vector<double> &values)
{
    std::sort(values.begin(), values.end());
    return (values[59] + values[60]) / 2;
}
}

int main()
{
    std::vector<unsigned> pixels(count);
    for (unsigned i = 0; i < pixels.size(); ++i) pixels[i] = i * 2654435761u;
    Picture a, b;
    std::vector<double> control, fused, ratios;
    for (int i = -20; i < 120; ++i)
    {
        pixels[(i + 20) * 7919] ^= 0x55aaff;
        const auto first = Convert(i % 2 != 0, pixels.data(), i % 2 ? b : a);
        const auto second = Convert(i % 2 == 0, pixels.data(), i % 2 ? a : b);
        if (a.guest != b.guest || a.full != b.full || a.written != b.written) return 1;
        if (i < 0) continue;
        control.push_back(i % 2 ? second : first);
        fused.push_back(i % 2 ? first : second);
        ratios.push_back(fused.back() / control.back());
    }
    std::printf("pairs=120 control_ms=%.4f fused_ms=%.4f median_ratio=%.4f\n",
                Median(control), Median(fused), Median(ratios));
}
