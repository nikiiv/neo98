// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

namespace AndroidPointer
{
// A two-finger tap clicks only after both contacts lift. Track pointer IDs
// because either finger may become Android pointer zero during the lift.
struct SecondaryTap
{
    struct Contact { int id; float x, y; };
    Contact contacts[2]{};
    bool possible = false;

    void Start(Contact a, Contact b)
    {
        contacts[0] = a;
        contacts[1] = b;
        possible = true;
    }

    void Track(Contact point)
    {
        const auto &start = contacts[point.id == contacts[0].id ? 0 : 1];
        const float dx = point.x - start.x, dy = point.y - start.y;
        if (start.id != point.id || dx * dx + dy * dy > 48 * 48) possible = false;
    }

    bool Finish(long long duration_ns)
    {
        const bool tap = possible && duration_ns >= 0 && duration_ns <= 500000000;
        possible = false;
        return tap;
    }
};

struct Step { int x, y; };

// Keep fractions between packets. Constrain the reported position, never
// the relative travel: the next movement at an edge still steers the ship.
struct Relative
{
    double remainder_x = 0, remainder_y = 0;
    double pad_x = 0, pad_y = 0;
    bool portrait_pad = false;
    bool pad_contact = false;
    bool pad_tap = false;

    void StartPad(double x, double y)
    {
        pad_x = x;
        pad_y = y;
        pad_contact = pad_tap = true;
    }

    bool EndPad()
    {
        const bool click = pad_contact && pad_tap;
        pad_contact = pad_tap = false;
        return click;
    }

    static int Axis(double &remainder, double pixels, int screen, int view, int &position)
    {
        remainder += pixels * screen / view;
        int delta = int(remainder);
        remainder -= delta;
        position += delta;
        if (position < 0) position = 0;
        if (position >= screen) position = screen - 1;
        return delta;
    }

    Step MovePad(double px, double py, int w, int h, int vw, int vh, int &x, int &y)
    {
        if (!pad_contact) return {};
        // A full cover stroke on the Tab S9 traverses about half the
        // StarLancer menu at unit gain. Scale only raw pad travel.
        constexpr double gain = 2.0;
        const double dx = (px - pad_x) * gain, dy = (py - pad_y) * gain;
        // A portrait digitizer mounted in a landscape cover reports right
        // as +Y and down as -X. Rotate before scaling to the game picture.
        auto delta = portrait_pad && vw > vh ? Move(dy, -dx, w, h, vw, vh, x, y)
                                             : Move(dx, dy, w, h, vw, vh, x, y);
        pad_x = px;
        pad_y = py;
        if (delta.x || delta.y) pad_tap = false;
        return delta;
    }

    Step Move(double dx, double dy, int w, int h, int vw, int vh, int &x, int &y)
    {
        return {Axis(remainder_x, dx, w, vw, x), Axis(remainder_y, dy, h, vh, y)};
    }
};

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
