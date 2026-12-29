// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#ifdef __ANDROID__
struct ANativeWindow;
#endif
namespace Gpu { class Backend; }
namespace HostVulkan
{
// Vulkan provider for Direct3D fixed function, programmable shaders and Glide.
// Driver capabilities reflect the provider and optional runtime compiler.
Gpu::Backend *Install();
struct Options
{
    bool batch = true, strips = true, disjoint = true, fan_sets = true;
    bool bindings = true, descriptors = true, compact_vertices = true, clear = true;
    bool fast_color = true, combined_copy = true;
};
Gpu::Backend *InstallConfigured(const char *path, bool measure, const Options &options);
// The first installation selects the process-wide cache. Only use a
// host-private path. Call SavePipelineCache on the renderer owner thread.
Gpu::Backend *InstallWithCache(const char *path, bool measure);
struct PipelineStatistics
{
    unsigned long long loaded, created, valid, hits, create_ns, load_ns;
};
PipelineStatistics PipelineCounters();
unsigned long long SavePipelineCache();
#ifdef __ANDROID__
bool AttachAndroid(ANativeWindow *window);
struct Statistics
{
    unsigned long long draws, submissions, readbacks;
};
Statistics Counters();
unsigned long long MergedDraws();
#else
// Optional desktop presentation on the SDL X11 child. Other hosts and native
// Wayland keep their existing presentation path. Detach before destroying it.
bool AttachX11(void *display, unsigned long window);
// The same for a host that owns the screen: buffers of the screen's size, in
// one of the layouts (DRM format modifiers) its display engine shows.
struct ScreenBuffer
{
    int fd = -1;   // a dmabuf, XRGB8888; it stays the backend's
    unsigned offset = 0, stride = 0, width = 0, height = 0;
    unsigned long long modifier = 0;
};
bool AttachScreen(unsigned width, unsigned height, const unsigned long long *layouts, unsigned count);
#endif
void Detach();
bool CanPresent(const unsigned char *bits);
bool Present(const unsigned char *bits, int width, int height, int canvas_width = 0, int canvas_height = 0);
#ifndef __ANDROID__
// The picture into the buffer the screen does not show. The guest's part of
// it starts at x, y and is width x height large. The caller shows the buffer
// before it asks for the next one.
struct ScreenArea { int x, y, width, height; };
bool Draw(const unsigned char *bits, const ScreenArea &area, int canvas_width, int canvas_height, ScreenBuffer &shown);
#endif
void ReadScanout(const unsigned char *bits);
}
