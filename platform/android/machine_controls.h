// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "machine_network.h"
#include "../../tools/host_vulkan.h"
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
    Wireless wireless;
    HostVulkan::Options video;
    bool fast_scale = true, align_polls = true, idle_deadlines = true;
    bool shared_exits = true, short_blocks = false;
    int boot = 0;
    bool fps = false, high_resolution = false;
    bool online = true, lan = false, wifi = false;
    bool auto_pause = true, shortcut = true, readonly = false;
    bool manual = false, menu = false, released = false;
    std::string drive, disc, restore_id, cache_dir;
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

    static void Publish(JNIEnv *env, jclass, jlong address, jboolean power, jint ip, jint speed,
                        jstring message, jobjectArray names, jintArray signals, jintArray flags)
    {
        const auto count = env->GetArrayLength(names);
        if (count > AH_MAX_NETWORKS || env->GetArrayLength(flags) != count ||
            env->GetArrayLength(signals) != count) return;
        auto &state = *reinterpret_cast<Controls *>(address);
        AH_Status status{};
        status.wifi_on = power;
        status.wifi_address = ip;
        status.wifi_bitrate = speed;
        HostDeviceService::Text(status.message, String(env, message));
        jint levels[AH_MAX_NETWORKS], security[AH_MAX_NETWORKS];
        env->GetIntArrayRegion(signals, 0, count, levels);
        env->GetIntArrayRegion(flags, 0, count, security);
        for (int i = 0; i < count; ++i)
        {
            if (env->PushLocalFrame(6) < 0) return;
            auto name = String(env, static_cast<jstring>(env->GetObjectArrayElement(names, i)));
            env->PopLocalFrame(nullptr);
            if (name.empty() || name.size() > 32) continue;
            auto &entry = status.network[status.networks++];
            entry.id = HostDeviceService::Id("wifi:" + name);
            entry.signal = std::clamp(levels[i], 0, 100);
            entry.flags = security[i];
            entry.ssid_bytes = name.size();
            memcpy(entry.ssid, name.data(), name.size());
            HostDeviceService::Text(entry.name, name);
            if (entry.flags & AH_NET_ACTIVE)
            {
                status.wifi_connected = 1;
                HostDeviceService::Text(status.wifi_name, name);
            }
        }
        state.wireless.Publish(status);
    }

    static void Pad(JNIEnv *env, jclass, jlong address, jboolean enabled, jboolean flight,
                    jint buttons, jint pov, jint pressed, jintArray axes)
    {
        auto &provider = reinterpret_cast<Controls *>(address)->wireless;
        AH_Joystick pad{};
        if (enabled)
        {
            const bool hat_buttons = flight && (buttons == 14 || buttons == 16);
            if (env->GetArrayLength(axes) != 6 || (!hat_buttons && buttons != 10 && buttons != 12)) return;
            jint values[6];
            env->GetIntArrayRegion(axes, 0, 6, values);
            pad.id = 1;
            pad.axes = 6;
            pad.buttons = buttons;
            pad.flags = flight ? AH_JOY_FLIGHT : AH_JOY_GAMEPAD;
            pad.pov = pov;
            pad.pressed = pressed;
            for (int i = 0; i < 6; ++i) pad.axis[i] = values[i];
            HostDeviceService::Text(pad.name, flight ? "Neo98 Flight Stick" : "Neo98 Xbox Gamepad");
        }
        provider.SetPad(pad);
    }

    bool Bind(ANativeActivity *a, bool launch_fps, bool launch_high)
    {
        auto *env = a->env;
        auto cls = env->GetObjectClass(a->clazz);
        const JNINativeMethod command{const_cast<char *>("command"),
            const_cast<char *>("(JLjava/lang/String;Ljava/lang/String;Z)V"), reinterpret_cast<void *>(Queue)};
        const JNINativeMethod methods[]{command,
            {const_cast<char *>("publishWifi"), const_cast<char *>("(JZIILjava/lang/String;[Ljava/lang/String;[I[I)V"),
             reinterpret_cast<void *>(Publish)},
            {const_cast<char *>("publishPad"), const_cast<char *>("(JZZIII[I)V"),
             reinterpret_cast<void *>(Pad)}};
        if (env->RegisterNatives(cls, methods, 3) != JNI_OK) return false;
        update = env->GetMethodID(cls, "update", "(Ljava/lang/String;Ljava/lang/String;Z)V");
        auto config = env->GetMethodID(cls, "configuration", "(ZZ)[Ljava/lang/String;");
        auto peer = env->GetFieldID(cls, "peer", "J");
        if (!config || !update || !peer) return false;
        env->SetLongField(a->clazz, peer, reinterpret_cast<jlong>(this));
        auto args = static_cast<jobjectArray>(env->CallObjectMethod(a->clazz, config, jboolean(launch_fps), jboolean(launch_high)));
        if (!args || env->GetArrayLength(args) != 14) return false;
        auto value = [&](int i) {
            return String(env, static_cast<jstring>(env->GetObjectArrayElement(args, i)));
        };
        boot = atoi(value(0).c_str());
        restore_id = value(11);
        cache_dir = value(12);
        // Named tokens keep the System panel independent of enum order.
        const std::string system = " " + value(13) + " ";
        auto enabled = [&](const char *key) { return system.find(std::string(" ") + key + " ") != std::string::npos; };
        video.batch = enabled("batch");
        video.strips = enabled("strips");
        video.disjoint = enabled("disjoint");
        video.fan_sets = enabled("fanSets");
        video.bindings = enabled("bindings");
        video.descriptors = enabled("descriptors");
        video.compact_vertices = enabled("compactVertices");
        video.clear = enabled("clearUpload");
        video.fast_color = enabled("fastColor");
        video.combined_copy = enabled("combinedCopy");
        fast_scale = enabled("fastScale");
        align_polls = enabled("alignPolls");
        idle_deadlines = enabled("idleDeadlines");
        shared_exits = enabled("sharedExits");
        short_blocks = enabled("shortBlocks");
        drive = value(1);
        disc = value(2);
        readonly = value(3) == "true";
        auto_pause = value(4) == "true";
        shortcut = value(5) == "true";
        fps = value(6) == "true";
        online = value(7) == "true";
        lan = value(8) == "true";
        wifi = value(9) == "true";
        high_resolution = value(10) == "true";
        wireless.Enable(wifi);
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
