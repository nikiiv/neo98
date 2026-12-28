// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "../../src/host_devices.h"
#include "../../tools/host_devices/platform.h"
#include <algorithm>
#include <atomic>
#include <cstring>
#include <mutex>

namespace AndroidMachine
{
// Windows polls the same hardware ABI used on macOS and Linux. Only
// Android's UI thread touches WifiManager and permission dialogs.
struct Wireless final : HostDevices::Provider
{
    std::atomic<unsigned> requested{0};
    std::mutex guard;
    AH_Joystick pad{};
    AH_Status snapshot{};
    bool enabled = false;
    bool started = false, missing = false;
    unsigned next_check = 0;

    Wireless() { snapshot.version = AH_VERSION; }
    ~Wireless() override
    {
        if (HostDevices::current == this) HostDevices::current = nullptr;
    }

    void Enable(bool value)
    {
        std::lock_guard lock(guard);
        enabled = value;
        if (!enabled)
        {
            // Explorer caches the last generation across adapter removal.
            auto next = snapshot.generation + 1;
            snapshot = {};
            snapshot.version = AH_VERSION;
            snapshot.generation = next;
            requested = 0;
        }
    }

    void Publish(AH_Status &fresh)
    {
        std::lock_guard lock(guard);
        if (!enabled) return;
        fresh.version = AH_VERSION;
        fresh.features = AH_WIFI;
        fresh.generation = snapshot.generation + 1;
        fresh.last_action = snapshot.last_action ? snapshot.last_action : AH_SCAN;
        fresh.adapters = 1;
        HostDeviceService::Text(fresh.adapter_name[0], "Android Wi-Fi");
        snapshot = fresh;
    }

    // Controller availability is independent of Wi-Fi power and scan generations.
    void SetPad(const AH_Joystick &value)
    {
        std::lock_guard lock(guard);
        pad = value;
    }

    AH_Power Power() override { return {1, 128, 255, 0, ~0u, ~0u}; }
    unsigned Frame(void *, unsigned, unsigned &done) override { done = 0; return 50; }

    unsigned Status(AH_Status &out) override
    {
        std::lock_guard lock(guard);
        out = snapshot;
        out.features |= AH_JOYSTICK;
        if (pad.axes)
        {
            out.joysticks = 1;
            out.joystick[0] = pad;
        }
        return 0;
    }

    unsigned Action(const AH_Request &request) override
    {
        if (request.version != AH_VERSION) return 87;
        if (request.action == AH_SELECT_ADAPTER) return request.id ? 87 : 0;
        if (request.action != AH_SCAN && request.action != AH_CONNECT_HIDDEN &&
            (request.action < AH_CONNECT || request.action > AH_FORGET)) return 50;
        {
            std::lock_guard lock(guard);
            if (!enabled) return 1167;
            snapshot.last_action = request.action;
            // Android owns the radio and credentials. Never forward a key
            // supplied by a Windows process or change a saved device profile.
            if (request.action != AH_SCAN)
                HostDeviceService::Text(snapshot.message, "Use Android Wi-Fi settings to change the connection.");
            requested = request.action;
        }
        return 0;
    }
};
}
