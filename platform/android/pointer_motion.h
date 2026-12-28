// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

namespace AndroidPointer
{
struct Step { int x, y; };

// Coordinates here have already been scaled into the current Windows mode.
// DirectInput keeps USER's cursor stationary even while a game moves its
// own cursor. Only consecutive samples from the same host pointer give
// the distance the hand moved.
struct Motion
{
    int device = -1;
    int width = 0, height = 0;
    int last_x = 0, last_y = 0;
    int start_x = 0, start_y = 0;
    bool exclusive = false, mouse = false;

    void Reset() { *this = {}; }

    bool Dragged() const
    {
        return last_x - start_x > 2 || last_x - start_x < -2 ||
               last_y - start_y > 2 || last_y - start_y < -2;
    }

    Step Move(int id, bool hardware, bool captured, bool down,
              int w, int h, int x, int y, int cursor_x, int cursor_y)
    {
        Step delta{x - cursor_x, y - cursor_y};
        const bool anchor = exclusive != captured || device != id || mouse != hardware ||
                            width != w || height != h || down;
        if (anchor) { start_x = x; start_y = y; }
        if (captured) delta = anchor ? Step{} : Step{x - last_x, y - last_y};
        device = id;
        width = w;
        height = h;
        exclusive = captured;
        mouse = hardware;
        last_x = x;
        last_y = y;
        return delta;
    }
};
}
