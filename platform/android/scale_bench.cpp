// SPDX-License-Identifier: GPL-2.0-or-later
// Point sampling into RAM or an offscreen Android buffer queue.
#ifdef __ANDROID__
#include <memory>
#include <media/NdkImageReader.h>
#include <android/native_window.h>
#include "../../tools/guest_screen_scale.h"
#endif
#include "desktop_scale.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>

using ScaleFunction = void (*)(uint32_t *, int, int, int, const unsigned char *, int, int, bool);

// Freeze the pre-EXP-023 nearest path as the independent oracle.
[[gnu::noinline]] void Stock(uint32_t *output, int stride, int width, int height,
                             const unsigned char *pixels, int sw, int sh, bool)
{
    for (int y = 0; y < height; ++y)
    {
        auto src = pixels + (y * sh / height) * sw * 4;
        for (int x = 0; x < width; ++x)
            output[x] = AndroidFrames::Pixel(src + x * sw / width * 4);
        output += stride;
    }
}

// EXP-006 control.
[[gnu::noinline]] void Columns(uint32_t *output, int stride, int width, int height,
                               const unsigned char *pixels, int sw, int sh, bool)
{
    std::vector<int> offsets(width);
    for (int x = 0; x < width; ++x) offsets[x] = x * sw / width * 4;
    for (int y = 0; y < height; ++y)
    {
        auto src = pixels + (y * sh / height) * sw * 4;
        for (int x = 0; x < width; ++x)
            output[x] = AndroidFrames::Pixel(src + offsets[x]);
        output += stride;
    }
}

using Clock = std::chrono::steady_clock;
constexpr ScaleFunction functions[] = {Stock, Columns,
    [](uint32_t *out, int stride, int w, int h, const unsigned char *in, int sw, int sh, bool desktop) {
        AndroidFrames::Scale(out, stride, w, h, in, sw, sh, desktop);
    }};
constexpr const char *names[] = {"stock", "columns", "candidate"};
constexpr int count = sizeof(functions) / sizeof(functions[0]);

#ifdef __ANDROID__
// ANativeWindow producer, immediate image reader consumer. No display
// refresh or SurfaceFlinger. Read back the last cycle outside the timers.
bool Window()
{
    constexpr int width = 2960, height = 1848, sw = 1280, sh = 1024;
    int x, y, w, h;
    GuestScreenScale::PictureInWindow(width, height, sw, sh, x, y, w, h);
    if (y || h != height) return false;
    AImageReader *reader = nullptr;
    if (AImageReader_new(width, height, AIMAGE_FORMAT_RGBA_8888, 2, &reader) != AMEDIA_OK)
        return false;
    std::unique_ptr<AImageReader, decltype(&AImageReader_delete)> owner(reader, AImageReader_delete);
    ANativeWindow *window = nullptr;
    if (AImageReader_getWindow(reader, &window) != AMEDIA_OK) return false;
    std::vector<unsigned char> image(sw * sh * 4);
    for (size_t i = 0; i < image.size(); ++i)
        image[i] = (i * 193u) ^ (i >> 7);
    std::vector<uint32_t> expected(width * height, 0xff000000);
    std::vector<double> paint[count], total[count];
    for (int i = -12; i < 90; ++i)
    {
        image[i + 12] ^= 0x59;
        if (i == 89)
            Stock(expected.data() + x, width, w, h, image.data(), sw, sh, false);
        for (int k = 0; k < count; ++k)
        {
            int arm = (i + 12 + k) % count;
            ANativeWindow_Buffer out{};
            auto start = Clock::now();
            if (ANativeWindow_lock(window, &out, nullptr)) return false;
            auto locked = Clock::now();
            if (out.width != width || out.height != height || out.format != WINDOW_FORMAT_RGBA_8888)
            {
                ANativeWindow_unlockAndPost(window);
                return false;
            }
            auto pixels = static_cast<uint32_t *>(out.bits);
            for (int row = 0; row < height; ++row)
            {
                auto p = pixels + row * out.stride;
                std::fill_n(p, x, 0xff000000u);
                std::fill(p + x + w, p + width, 0xff000000u);
            }
            functions[arm](pixels + x, out.stride, w, h, image.data(), sw, sh, false);
            auto drawn = Clock::now();
            if (ANativeWindow_unlockAndPost(window)) return false;
            auto end = Clock::now();
            if (i >= 0)
            {
                paint[arm].push_back(std::chrono::duration<double, std::milli>(drawn - locked).count());
                total[arm].push_back(std::chrono::duration<double, std::milli>(end - start).count());
            }
            AImage *frame = nullptr;
            if (AImageReader_acquireNextImage(reader, &frame) != AMEDIA_OK) return false;
            std::unique_ptr<AImage, decltype(&AImage_delete)> acquired(frame, AImage_delete);
            if (i != 89) continue;
            uint8_t *data = nullptr;
            int length, stride;
            if (AImage_getPlaneRowStride(frame, 0, &stride) != AMEDIA_OK ||
                AImage_getPlaneData(frame, 0, &data, &length) != AMEDIA_OK ||
                stride < width * 4 || length < (height - 1) * stride + width * 4)
                return false;
            for (int row = 0; row < height; ++row)
                if (memcmp(data + row * stride, expected.data() + row * width, width * 4))
                    return false;
        }
    }
    for (int i = 0; i < count; ++i)
    {
        auto &p = paint[i], &t = total[i];
        std::sort(p.begin(), p.end());
        std::sort(t.begin(), t.end());
        printf("window=%s draw=%.3f p95_draw=%.3f total=%.3f p95_total=%.3f\n",
               names[i], (p[44] + p[45]) / 2, p[85], (t[44] + t[45]) / 2, t[85]);
    }
    return true;
}
#endif

bool Run(int sw, int sh, int width, int height, int pitch, bool measure)
{
    // One byte of misalignment, no padding after the last source row.
    std::vector<unsigned char> image(sw * sh * 4 + 1);
    for (size_t i = 0; i < image.size(); ++i)
        image[i] = (i * 193u) ^ (i >> 7);
    std::vector<uint32_t> outputs[count];
    for (auto &row : outputs) row.resize(size_t(pitch) * height + 2, 0x66ccff);
    std::vector<double> times[count];
    // Balance first/second/last over whole cycles. Include plan construction.
    for (int i = measure ? -12 : 0; i < (measure ? 90 : 1); ++i)
    {
        image[1 + (i + 12) % (image.size() - 1)] ^= 0x59;
        for (int k = 0; k < count; ++k)
        {
            int arm = (i + 12 + k) % count;
            auto start = Clock::now();
            functions[arm](outputs[arm].data() + 1, pitch, width, height, image.data() + 1, sw, sh, false);
            auto elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            if (i >= 0) times[arm].push_back(elapsed);
        }
    }
    for (int i = 1; i < count; ++i)
        if (outputs[0] != outputs[i])
        {
            fprintf(stderr, "Output mismatch arm %d at %dx%d -> %dx%d\n", i, sw, sh, width, height);
            return false;
        }
    if (measure)
    {
        printf("width=%d", sw);
        for (int i = 0; i < count; ++i)
        {
            auto &t = times[i];
            std::sort(t.begin(), t.end());
            printf(" %s=%.3f p95_%s=%.3f", names[i], (t[44] + t[45]) / 2, names[i], t[85]);
        }
        puts("");
    }
    return true;
}

int main(int argc, char **argv)
{
    for (int sw = 1; sw <= 41; ++sw)
        for (int w = 1; w <= 129; ++w)
            if (!Run(sw, 7, w, 11, w + 3, false)) return 1;
    if (argc == 2 && !strcmp(argv[1], "--check")) return 0;
#ifdef __ANDROID__
    if (argc == 2 && !strcmp(argv[1], "--window"))
    {
        if (Window()) return 0;
        fprintf(stderr, "Window setup, post or pixel check failed\n");
        return 1;
    }
#endif
    bool target = argc == 2 && !strcmp(argv[1], "--1280");
    if (argc != 1 && !target) return 2;
    for (int sw : {640, 800, 1024, 1280})
    {
        if (target && sw != 1280) continue;
        int sh = sw == 1280 ? 1024 : sw * 3 / 4;
        if (!Run(sw, sh, 1848 * sw / sh, 1848, 2976, true)) return 1;
    }
}
