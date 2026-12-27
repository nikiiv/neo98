// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/gpu_backend.h"
#include "../../tools/host_vulkan.h"
#include <android/log.h>
#include <array>


namespace
{
constexpr int Size = 128;
constexpr unsigned Left = 0xff105080, Right = 0xff30c060;

bool Render(Gpu::Backend &gpu, const Gpu::Surface &surface)
{
    if (!gpu.PixelShaders() || !gpu.Begin(surface, nullptr))
        return false;
    Gpu::State state;
    state.viewport_width = state.viewport_height = Size;
    state.render[22] = 1;
    gpu.Clear(1, 0xffff00ff, 1, 0, nullptr, 0, state);
    struct Vertex { float x, y, z, rhw; unsigned color; };
    Gpu::Draw draw;
    draw.primitive = Gpu::TriangleList;
    draw.fvf = 0x44;
    draw.stride = sizeof(Vertex);
    draw.vertex_count = 6;
    draw.primitive_count = 2;
    for (float x : {0.f, 64.f})
    {
        const Vertex quad[] = {{x, 0, 0, 1, Left}, {x + 64, 0, 0, 1, Left}, {x, Size, 0, 1, Left},
                               {x, Size, 0, 1, Left}, {x + 64, 0, 0, 1, Left}, {x + 64, Size, 0, 1, Left}};
        draw.vertices = reinterpret_cast<const unsigned char *>(quad);
        // Right half uses the same translated ps.1.0 program as test_vulkan.
        static constexpr unsigned constant[] = {0xffff0100u, 1, 0x800f0000u, 0xa0e40000u, 0xffff};
        if (x != 0)
        {
            state.pixel_shader = {constant, 5, 101};
            auto *color = state.ps_constants[0];
            color[0] = 48.f / 255;
            color[1] = 192.f / 255;
            color[2] = 96.f / 255;
            color[3] = 1.f;
        }
        gpu.Draw(draw, state);
    }
    gpu.End();
    return true;
}
}

bool RenderProbe(ANativeWindow *window, int width, int height)
{
    auto *gpu = HostVulkan::Install();
    if (!gpu || !HostVulkan::AttachAndroid(window))
        return false;
    std::array<unsigned, Size * Size> pixels{};
    Gpu::Surface surface;
    surface.bits = reinterpret_cast<unsigned char *>(pixels.data());
    surface.width = surface.height = Size;
    surface.pitch = Size * 4;
    surface.bit_count = 32;
    surface.r_mask = 0xff0000;
    surface.g_mask = 0xff00;
    surface.b_mask = 0xff;
    bool passed = Render(*gpu, surface);
    if (passed)
    {
        gpu->Sync(surface, false);
        unsigned bad = 0;
        for (int i = 0; i < Size * Size; ++i)
            bad += (pixels[i] & 0xffffff) != ((i % Size < Size / 2 ? Left : Right) & 0xffffff);
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "%s Vulkan offscreen pixels=%d mismatches=%u %08x %08x",
                            gpu->Name(), Size * Size, bad, pixels[Size / 4], pixels[3 * Size / 4]);
        passed = !bad && HostVulkan::Present(surface.bits, width, height);
    }
    gpu->Release(surface.bits, sizeof pixels);
    __android_log_print(passed ? ANDROID_LOG_INFO : ANDROID_LOG_ERROR, "Neo98",
                        "Vulkan probe %s", passed ? "PASS" : "FAIL");
    return passed;
}
