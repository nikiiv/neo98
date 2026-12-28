// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

// UI-thread mapping. The six WinMM axes are X, Y, Z, R, U, V.
final class GamepadState {
    boolean flight, triggerButtons, hatButtons;
    int leftZone = 12, rightZone = 12, threshold = 50;
    int buttons, pov = 65535;
    final int[] axes = new int[6];
    private double throttle, rate;
    private long lastTime;
    private int triggers;

    // A settings preview can move the throttle without changing the game.
    void copySettings(GamepadState source) {
        flight = source.flight;
        triggerButtons = source.triggerButtons;
        hatButtons = source.hatButtons;
        leftZone = source.leftZone;
        rightZone = source.rightZone;
        threshold = source.threshold;
        throttle = source.throttle;
    }

    private static double scale(double x, double y, int zone) {
        double radius = Math.hypot(x, y);
        double dead = zone / 100.0;
        if (radius <= dead) return 0;
        return Math.min(1, (radius - dead) / (1 - dead)) / radius;
    }

    private static int axis(double value) {
        return (int)Math.round(65535 * Math.max(0, Math.min(1, value)));
    }

    boolean useHatButtons() {
        return flight && hatButtons;
    }

    int baseButtons() {
        return triggerButtons ? 12 : 10;
    }

    int buttonCount() {
        return baseButtons() + (useHatButtons() ? 4 : 0);
    }

    static int hat(int x, int y) {
        if (x == 0 && y == 0) return 65535;
        return Math.floorMod((int)Math.round(Math.atan2(x, -y) * 4 / Math.PI), 8) * 4500;
    }

    private int trigger(int bit, double value) {
        int limit = (triggers & bit) == 0 ? threshold : threshold - 10;
        return value > 0 && value * 100 >= limit ? bit : 0;
    }

    boolean advance(long now) {
        throttle = Math.max(0, Math.min(1, throttle + rate * (now - lastTime) / 2000));
        lastTime = now;
        if (flight) axes[2] = axis(throttle);
        return (rate < 0 && throttle > 0) || (rate > 0 && throttle < 1);
    }

    void map(long now, double x, double y, double rx, double ry,
             double lt, double rt, int pressed, int horizontal, int vertical) {
        advance(now);
        double left = scale(x, y, leftZone), right = scale(rx, ry, rightZone);
        rate = flight ? -ry * right : 0;
        axes[0] = axis(.5 + x * left / 2);
        axes[1] = axis(.5 + y * left / 2);
        axes[2] = flight ? axis(throttle) : axis(.5 + rx * right / 2);
        axes[3] = axis(.5 + (flight ? rx : ry) * right / 2);
        axes[4] = axis(lt);
        axes[5] = axis(rt);
        triggers = triggerButtons ? trigger(1024, lt) | trigger(2048, rt) : 0;
        buttons = pressed | triggers;
        if (useHatButtons()) {
            // The shared driver reserves -1 for no POV, 65535 for a centered hat.
            pov = -1;
            int mask = (vertical < 0 ? 1 : vertical > 0 ? 4 : 0)
                    | (horizontal > 0 ? 2 : horizontal < 0 ? 8 : 0);
            buttons |= mask << baseButtons();
        } else pov = hat(horizontal, vertical);
    }

    void release(long now) {
        map(now, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    }
}
