// SPDX-License-Identifier: GPL-2.0-or-later
#include <android/log.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <unistd.h>

void ProbeCpu();

namespace
{
void Created(ANativeActivity *, ANativeWindow *window)
{
    ANativeWindow_Buffer buffer{};
    if (ANativeWindow_setBuffersGeometry(window, 0, 0, WINDOW_FORMAT_RGBA_8888) ||
        ANativeWindow_lock(window, &buffer, nullptr))
    {
        __android_log_print(ANDROID_LOG_ERROR, "Neo98", "surface lock failed");
        return;
    }
    for (int y = 0; y < buffer.height; ++y)
    {
        auto row = static_cast<uint32_t *>(buffer.bits) + y * buffer.stride;
        for (int x = 0; x < buffer.width; ++x)
            row[x] = x < buffer.width / 2 ? 0xff805010 : 0xff60c030;
    }
    int result = ANativeWindow_unlockAndPost(window);
    __android_log_print(result ? ANDROID_LOG_ERROR : ANDROID_LOG_INFO, "Neo98",
                        "surface %dx%d post=%d", buffer.width, buffer.height, result);
}
}

extern "C" void ANativeActivity_onCreate(ANativeActivity *activity, void *, size_t)
{
    ProbeCpu();
    auto callbacks = activity->callbacks;
    callbacks->onResume = [](ANativeActivity *) { __android_log_print(ANDROID_LOG_INFO, "Neo98", "resume"); };
    callbacks->onPause = [](ANativeActivity *) { __android_log_print(ANDROID_LOG_INFO, "Neo98", "pause"); };
    callbacks->onNativeWindowCreated = Created;
    callbacks->onNativeWindowDestroyed = [](ANativeActivity *, ANativeWindow *) {
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "surface destroyed");
    };
    __android_log_print(ANDROID_LOG_INFO, "Neo98", "native arm64 page=%ld", sysconf(_SC_PAGESIZE));
}
