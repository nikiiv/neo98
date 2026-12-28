// SPDX-License-Identifier: GPL-2.0-or-later
// Android's wireless guest ABI without the SDK or a real SSID.
#include "../platform/android/machine_network.h"
#include <cassert>

int main()
{
    AndroidMachine::Wireless radio;
    AH_Status out{};
    AH_Request scan{};
    scan.version = AH_VERSION;
    scan.action = AH_SCAN;
    assert(!radio.Status(out) && out.version == AH_VERSION && out.features == AH_JOYSTICK);
    assert(radio.Action(scan) == 1167 && !radio.requested);

    AH_Joystick pad{};
    pad.axes = 6;
    pad.pressed = 0x401;
    radio.SetPad(pad);
    radio.Enable(true);
    AH_Status visible{};
    visible.wifi_on = 1;
    visible.networks = 1;
    visible.network[0].id = 42;
    radio.Publish(visible);
    assert(!radio.Status(out) && out.features == (AH_WIFI | AH_JOYSTICK) && out.networks == 1);
    assert(out.joysticks == 1 && out.joystick[0].pressed == 0x401);
    const auto first = out.generation;

    // A guest request runs on the translated side of DeviceIoControl.
    // The host drains an action ID after the pump, with no UI or credential.
    assert(!radio.Action(scan) && radio.requested.exchange(0) == AH_SCAN);
    AH_Request join{};
    join.version = AH_VERSION;
    join.action = AH_CONNECT;
    join.id = 42;
    assert(!radio.Action(join) && radio.requested.exchange(0) == AH_CONNECT);
    assert(!radio.requested);

    assert(!radio.Action(scan));
    radio.Enable(false);
    radio.Publish(visible); // a scan callback that crossed the disable
    assert(!radio.Status(out) && !out.networks && out.features == AH_JOYSTICK && !radio.requested);
    assert(out.joysticks == 1 && out.joystick[0].axes == 6);
    radio.SetPad({});
    assert(!radio.Status(out) && !out.joysticks && !out.joystick[0].pressed);
    assert(out.generation != first);
    radio.Enable(true);
    radio.Publish(visible);
    assert(!radio.Status(out) && out.generation != first && out.networks == 1);

    // Non-network hardware requests never launch Android settings.
    scan.action = AH_EJECT;
    assert(radio.Action(scan) == 50 && !radio.requested);
}
