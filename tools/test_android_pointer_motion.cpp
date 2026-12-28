// SPDX-License-Identifier: GPL-2.0-or-later
// Host regression for the Android adapter. No NDK or guest drive required.
#include "../platform/android/pointer_motion.h"
#include "guest_screen_scale.h"
#include <cassert>
#include <initializer_list>

int main()
{
    AndroidPointer::SecondaryTap tap;
    tap.Start({7, 180, 90}, {3, 300, 90});
    tap.Track({3, 299, 93}); // first finger lifted, index zero now has ID 3
    assert(tap.Finish(180000000));
    assert(!tap.Finish(180000000)); // duplicate lift
    tap.Start({1, 120, 10}, {2, 200, 10});
    tap.Track({2, 280, 10});
    assert(!tap.Finish(80000000)); // two-finger swipe
    tap.Start({1, 120, 10}, {2, 200, 10});
    assert(!tap.Finish(700000000)); // stationary hold
    tap.Start({1, 120, 10}, {2, 200, 10});
    tap.Track({4, 200, 10});
    assert(!tap.Finish(120000000)); // replaced finger

    AndroidPointer::Motion pointer;
    auto move = [&](int x, int y, bool down = false) {
        return pointer.Move(14, true, true, down, 640, 480, x, y, 320, 200);
    };

    // StarLancer recenters USER at (320,200) every poll. An off-center
    // contact and repeated button packets must not steer the ship.
    auto delta = move(365, 201, true);
    assert(!delta.x && !delta.y);
    int total = 0;
    for (int x = 366; x <= 375; ++x)
    {
        delta = move(x, 201);
        assert(delta.x == 1 && delta.y == 0);
        total += delta.x;
    }
    assert(total == 10);
    assert(pointer.Dragged());
    delta = move(375, 201);
    assert(!delta.x && !delta.y);
    delta = move(367, 205);
    assert(delta.x == -8 && delta.y == 4);

    // A batched hover covers the same hand distance as many small moves.
    pointer.Reset();
    delta = move(125, 211);
    assert(!delta.x && !delta.y);
    delta = move(135, 211);
    assert(delta.x == total && !delta.y);
    delta = pointer.Move(14, true, true, false, 1280, 1024, 271, 450, 320, 200);
    assert(!delta.x && !delta.y);
    delta = pointer.Move(14, true, true, false, 1280, 1024, 277, 447, 320, 200);
    assert(delta.x == 6 && delta.y == -3);

    // Screen contact at another position and a second swipe both start
    // stationary. A finger drag uses only its own previous sample.
    for (int start : {100, 550})
    {
        delta = pointer.Move(5, false, true, true, 640, 480, start, 411, 320, 200);
        assert(!delta.x && !delta.y);
        delta = pointer.Move(5, false, true, false, 640, 480, start + 5, 401, 320, 200);
        assert(delta.x == 5 && delta.y == -10);
    }
    // A slow swipe can consist entirely of one-pixel steps. Treat the
    // whole contact as a drag before release can interpret it as a tap.
    for (int x = 200; x <= 205; ++x)
    {
        pointer.Move(5, false, true, x == 200, 640, 480, x, 139, 320, 200);
        assert(pointer.Dragged() == (x > 202));
    }
    delta = move(490, 75);
    assert(!delta.x && !delta.y);
    delta = pointer.Move(99, true, true, false, 640, 480, 111, 77, 320, 200);
    assert(!delta.x && !delta.y);

    // USER still gets the absolute desktop position after leaving a game.
    delta = pointer.Move(14, true, false, false, 1024, 768, 612, 331, 512, 384);
    assert(delta.x == 100 && delta.y == -53);
    delta = move(440, 350);
    assert(!delta.x && !delta.y);

    // The tablet's letterbox and desktop canvas map to the game's pixels.
    int left, top, width, height;
    GuestScreenScale::PictureInWindow(2960, 1848, 1024, 768, left, top, width, height);
    auto hover = [&](int px) {
        int x = (px - left) * 1024 / width, y = 924 * 768 / height;
        GuestScreenScale::CanvasToGuest(x, y, 640, 480, 1024, 768);
        return move(x, y);
    };
    pointer.Reset();
    hover(1480);
    total = 0;
    for (int px = 1481; px <= 1519; ++px)
        total += hover(px).x;
    assert(total == 10);

    // Captured movement keeps travelling at the edge and preserves fractions.
    AndroidPointer::Relative capture;
    int x = 638, y = 0;
    delta = capture.Move(16, -16, 640, 480, 2560, 1920, x, y);
    assert(delta.x == 4 && delta.y == -4 && x == 639 && y == 0);
    delta = capture.Move(16, -16, 640, 480, 2560, 1920, x, y);
    assert(delta.x == 4 && delta.y == -4 && x == 639 && y == 0);
    capture.StartPad(100, 100);
    delta = capture.MovePad(161, 84, 640, 480, 2560, 1920, x, y);
    assert(delta.x == 30 && delta.y == -8 && !capture.EndPad());
    capture.StartPad(800, 500);
    delta = capture.MovePad(800, 500, 640, 480, 2560, 1920, x, y);
    assert(!delta.x && !delta.y && capture.EndPad());
    capture.StartPad(5, 800);
    delta = capture.MovePad(8, 804, 640, 480, 2560, 1920, x, y);
    assert(delta.x == 2 && delta.y == 2 && !capture.EndPad());

    // Tab S9 cover. Right increased raw Y and up increased raw X.
    capture = {};
    capture.portrait_pad = true;
    capture.StartPad(420, 1030);
    delta = capture.MovePad(420, 1070, 640, 480, 2560, 1920, x, y);
    assert(delta.x == 20 && delta.y == 0);
    delta = capture.MovePad(460, 1070, 640, 480, 2560, 1920, x, y);
    assert(delta.x == 0 && delta.y == -20);
    delta = capture.MovePad(420, 1030, 640, 480, 2560, 1920, x, y);
    assert(delta.x == -20 && delta.y == 20);
    assert(!capture.EndPad());

    // A series of one-unit pad samples should cross the full title screen
    // without jumps. A lift between contacts adds no extra movement.
    capture.StartPad(100, 900);
    int vertical = 0;
    for (int raw = 101; raw <= 1000; ++raw)
    {
        delta = capture.MovePad(raw, 900, 640, 480, 2360, 1770, x, y);
        assert(delta.x == 0 && (delta.y == 0 || delta.y == -1));
        vertical += delta.y;
    }
    assert(vertical == -488 && !capture.EndPad());
}
