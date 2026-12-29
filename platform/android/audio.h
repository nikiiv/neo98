// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#ifdef NEO98_TIMINGS
#include "performance.h"
#endif
#include "../../src/sound.h"
#include <aaudio/AAudio.h>
#include <android/log.h>
#include <atomic>
#include <mutex>

// Keep the same Win98 mixer, rate, stereo format and callback granularity
// as the desktop device. Only the guest worker starts and closes the stream.
class AndroidAudio
{
  public:
    AndroidAudio()
    {
        Sound::Output output{};
        output.owner = this;
        output.Start = [](void *p) { return static_cast<AndroidAudio *>(p)->Start(); };
        output.Stop = [](void *p) { static_cast<AndroidAudio *>(p)->Close(); };
        output.Lock = [](void *p) { static_cast<AndroidAudio *>(p)->mutex.lock(); };
        output.Unlock = [](void *p) { static_cast<AndroidAudio *>(p)->mutex.unlock(); };
        output.block = Block;
        Sound::SetOutput(output);
    }
    ~AndroidAudio() { Sound::SetOutput({}); }

    void Active(bool active)
    {
        if (disconnected.exchange(false))
        {
            Close();
            if (active) Start();
        }
        if (active == playing) return;
        playing = active;
        if (stream)
        {
            if (active) AAudioStream_requestStart(stream);
            else AAudioStream_requestPause(stream);
        }
    }

    void Report()
    {
        if (!stream) return;
        std::lock_guard lock(mutex);
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "AAudio frames=%llu audible=%llu",
                            Sound::Shared().RenderedFrames(), Sound::Shared().AudibleFrames());
    }

  private:
    static constexpr int Block = 1024;
    AAudioStream *stream = nullptr;
    std::mutex mutex;
    std::atomic<bool> disconnected{false};
    bool playing = true;

    static aaudio_data_callback_result_t Render(AAudioStream *, void *opaque, void *samples, int32_t count)
    {
#ifdef NEO98_TIMINGS
        AndroidProfile::Scope timingAudio(AndroidProfile::audio);
#endif
        auto &self = *static_cast<AndroidAudio *>(opaque);
        std::lock_guard lock(self.mutex);
        Sound::Shared().Render(static_cast<short *>(samples), unsigned(count));
        return AAUDIO_CALLBACK_RESULT_CONTINUE;
    }

    bool Start()
    {
        if (stream) return true;
        AAudioStreamBuilder *builder = nullptr;
        auto result = AAudio_createStreamBuilder(&builder);
        if (result == AAUDIO_OK)
        {
            AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
            AAudioStreamBuilder_setSampleRate(builder, Sound::OutputRate);
            AAudioStreamBuilder_setChannelCount(builder, Sound::OutputChannels);
            AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_I16);
            AAudioStreamBuilder_setFramesPerDataCallback(builder, Block);
            AAudioStreamBuilder_setDataCallback(builder, Render, this);
            AAudioStreamBuilder_setErrorCallback(builder, [](AAudioStream *, void *opaque, aaudio_result_t) {
                static_cast<AndroidAudio *>(opaque)->disconnected = true;
            }, this);
            result = AAudioStreamBuilder_openStream(builder, &stream);
            AAudioStreamBuilder_delete(builder);
        }
        if (result == AAUDIO_OK && playing) result = AAudioStream_requestStart(stream);
        if (result == AAUDIO_OK) return true;
        __android_log_print(ANDROID_LOG_ERROR, "Neo98", "AAudio open: %s", AAudio_convertResultToText(result));
        Close();
        return false;
    }

    void Close()
    {
        if (stream) AAudioStream_close(stream);
        stream = nullptr;
    }
};
