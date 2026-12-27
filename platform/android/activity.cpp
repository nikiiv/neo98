// SPDX-License-Identifier: GPL-2.0-or-later
#include <android/log.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <unistd.h>
#include "../../tools/host_vulkan.h"

bool StartGuest(ANativeActivity *);
void ProbeCpu();
bool RenderProbe(ANativeWindow *, int, int);

namespace
{
void Created(ANativeActivity *, ANativeWindow *window)
{
    int width = ANativeWindow_getWidth(window);
    int height = ANativeWindow_getHeight(window);
    bool posted = RenderProbe(window, width, height);
    __android_log_print(posted ? ANDROID_LOG_INFO : ANDROID_LOG_ERROR, "Neo98",
                        "surface %dx%d post=%d", width, height, posted ? 0 : -1);
}
}

extern "C" void ANativeActivity_onCreate(ANativeActivity *activity, void *, size_t)
{
    if (StartGuest(activity)) return;
    ProbeCpu();
    auto callbacks = activity->callbacks;
    callbacks->onResume = [](ANativeActivity *) { __android_log_print(ANDROID_LOG_INFO, "Neo98", "resume"); };
    callbacks->onPause = [](ANativeActivity *) { __android_log_print(ANDROID_LOG_INFO, "Neo98", "pause"); };
    callbacks->onNativeWindowCreated = Created;
    callbacks->onNativeWindowDestroyed = [](ANativeActivity *, ANativeWindow *) {
        HostVulkan::Detach();
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "surface destroyed");
    };
    __android_log_print(ANDROID_LOG_INFO, "Neo98", "native arm64 page=%ld", sysconf(_SC_PAGESIZE));
}
