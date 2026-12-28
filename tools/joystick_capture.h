// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "../src/host_devices.h"
#include "../src/user.h"

namespace HostDevices
{
inline void CaptureInput(const AH_Status &status)
{
    const auto now = User::MessageClock();
    for (unsigned i = 0; i < 2; ++i)
    {
        auto &capture = captures[i];
        if (!capture.window) continue;
        if (i >= status.joysticks || !User::IsWindow(capture.window))
        {
            capture = {};
            continue;
        }
        if (capture.seen && int(now - capture.next) < 0) continue;
        capture.next = now + capture.period;

        const auto &joy = status.joystick[i];
        const unsigned buttons = joy.pressed & 15;
        const unsigned delta = buttons ^ capture.previous[3];
        auto moved = [&](unsigned axis) {
            const auto old = capture.previous[axis], value = joy.axis[axis];
            return (old > value ? old - value : value - old) > thresholds[i];
        };
        const unsigned xy = joy.axis[0] | (joy.axis[1] << 16);
        const bool always = !capture.changed_only || !capture.seen;
        if (always || moved(0) || moved(1))
            User::PostMessage(capture.window, 0x3a0 + i, buttons, xy);
        if (joy.axes > 2 && (always || moved(2)))
            User::PostMessage(capture.window, 0x3a2 + i, buttons, joy.axis[2]);
        if (delta & buttons)
            User::PostMessage(capture.window, 0x3b5 + i, buttons | ((delta & buttons) << 8), xy);
        if (delta & ~buttons)
            User::PostMessage(capture.window, 0x3b7 + i, buttons | ((delta & ~buttons) << 8), xy);
        for (unsigned axis = 0; axis < 3; ++axis) capture.previous[axis] = joy.axis[axis];
        capture.previous[3] = buttons;
        capture.seen = 1;
    }
}
}
