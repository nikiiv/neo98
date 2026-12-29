// SPDX-License-Identifier: GPL-2.0-or-later
#include "../machine_controls.h"

static AndroidMachine::Controls controls;

extern "C" void ANativeActivity_onCreate(ANativeActivity *activity, void *, size_t)
{
    if (!controls.Bind(activity, false, false) || !controls.system.cache ||
        controls.cache_dir.empty() || !controls.system.video.batch || !controls.system.shared_exits)
        activity->env->FatalError("Unexpected MachineActivity configuration");
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_neo98_android_PanelTest_received(JNIEnv *env, jclass, jstring action, jboolean flag)
{
    const auto name = AndroidMachine::Controls::String(env, action);
    for (const auto &event : controls.Drain())
        if (event.action == name && event.value == bool(flag)) return true;
    return false;
}
