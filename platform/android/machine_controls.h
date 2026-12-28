// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <android/native_activity.h>
#include <android/log.h>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <string>

namespace AndroidMachine
{
struct Message
{
    std::string action, text;
    bool value = false;
};

// Only the UI thread enqueues commands. The native worker drains them
// between guest pumps, including when a modal window has paused Windows.
struct Controls
{
    std::mutex guard;
    std::deque<Message> pending;
    int boot = 0;
    bool fps = false;
    bool auto_pause = true, shortcut = true, readonly = false;
    bool manual = false, menu = false, released = false;
    std::string drive, disc;
    jmethodID update = nullptr;

    // Android paths use UTF-8. JNI's modified UTF-8 splits supplementary
    // characters into two surrogate sequences, breaking real media paths.
    static std::string String(JNIEnv *env, jstring input)
    {
        jclass cls = env->GetObjectClass(input);
        auto bytes = env->GetMethodID(cls, "getBytes", "(Ljava/lang/String;)[B");
        auto data = static_cast<jbyteArray>(env->CallObjectMethod(input, bytes, env->NewStringUTF("UTF-8")));
        if (!data) return {};
        std::string result(env->GetArrayLength(data), '\0');
        env->GetByteArrayRegion(data, 0, result.size(), reinterpret_cast<jbyte *>(result.data()));
        return result;
    }

    static void Queue(JNIEnv *env, jclass, jlong address, jstring action, jstring text, jboolean flag)
    {
        auto &state = *reinterpret_cast<Controls *>(address);
        std::lock_guard lock(state.guard);
        state.pending.push_back({String(env, action), String(env, text), flag == JNI_TRUE});
    }

    bool Bind(ANativeActivity *a, bool launch_fps)
    {
        auto *env = a->env;
        auto cls = env->GetObjectClass(a->clazz);
        const JNINativeMethod command{const_cast<char *>("command"),
            const_cast<char *>("(JLjava/lang/String;Ljava/lang/String;Z)V"), reinterpret_cast<void *>(Queue)};
        if (env->RegisterNatives(cls, &command, 1) != JNI_OK) return false;
        update = env->GetMethodID(cls, "update", "(Ljava/lang/String;Ljava/lang/String;Z)V");
        auto config = env->GetMethodID(cls, "configuration", "(Z)[Ljava/lang/String;");
        auto peer = env->GetFieldID(cls, "peer", "J");
        if (!config || !update || !peer) return false;
        env->SetLongField(a->clazz, peer, reinterpret_cast<jlong>(this));
        auto args = static_cast<jobjectArray>(env->CallObjectMethod(a->clazz, config, jboolean(launch_fps)));
        if (!args || env->GetArrayLength(args) != 7) return false;
        auto value = [&](int i) {
            return String(env, static_cast<jstring>(env->GetObjectArrayElement(args, i)));
        };
        boot = atoi(value(0).c_str());
        drive = value(1);
        disc = value(2);
        readonly = value(3) == "true";
        auto_pause = value(4) == "true";
        shortcut = value(5) == "true";
        fps = value(6) == "true";
        return !env->ExceptionCheck();
    }

    std::deque<Message> Drain()
    {
        std::deque<Message> requests;
        std::lock_guard lock(guard);
        pending.swap(requests);
        return requests;
    }

    void Notify(ANativeActivity *activity, const char *event, const std::string &text = {}, bool flag = false)
    {
        JNIEnv *env = nullptr;
        auto *vm = activity->vm;
        bool attach = vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) == JNI_EDETACHED;
        if (attach && vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return;
        if (env && env->PushLocalFrame(8) == JNI_OK)
        {
            auto cls = env->FindClass("java/lang/String");
            auto init = env->GetMethodID(cls, "<init>", "([BLjava/lang/String;)V");
            auto data = env->NewByteArray(text.size());
            if (data)
            {
                env->SetByteArrayRegion(data, 0, text.size(), reinterpret_cast<const jbyte *>(text.data()));
                auto value = env->NewObject(cls, init, data, env->NewStringUTF("UTF-8"));
                if (value) env->CallVoidMethod(activity->clazz, update, env->NewStringUTF(event), value, jboolean(flag));
            }
            if (env->ExceptionCheck())
            {
                env->ExceptionDescribe();
                env->ExceptionClear();
            }
            env->PopLocalFrame(nullptr);
        }
        if (attach) vm->DetachCurrentThread();
    }
};
}
