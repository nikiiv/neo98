// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import java.util.Arrays;

public final class TestAndroidGamepad {
    public static void main(String[] args) {
        GamepadState s = new GamepadState();
        s.release(0);
        assert Arrays.equals(s.axes, new int[]{32768,32768,32768,32768,0,0});
        assert s.buttons == 0 && s.pov == 65535;
        int[][] directions = {{0,-1},{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1}};
        for (int i = 0; i < directions.length; i++)
            assert GamepadState.hat(directions[i][0], directions[i][1]) == i * 4500;
        assert GamepadState.hat(0,0) == 65535;
        // Clockwise from Up. Diagonal directions share two adjacent buttons.
        int[] masks = {1, 3, 2, 6, 4, 12, 8, 9};
        GamepadState stick = new GamepadState();
        stick.flight = true;
        stick.release(0);
        assert stick.pov == 65535 && stick.buttonCount() == 10;
        stick.hatButtons = true;
        for (boolean triggers : new boolean[]{false, true}) {
            stick.triggerButtons = triggers;
            int base = triggers ? 12 : 10;
            assert stick.buttonCount() == base + 4;
            for (int i = 0; i < directions.length; i++) {
                stick.map(i, 0, 0, 0, 0, 1, 1, 1, directions[i][0], directions[i][1]);
                assert stick.buttons == ((masks[i] << base) | (triggers ? 3072 : 0) | 1);
                assert stick.pov == -1 && stick.axes[4] == 65535 && stick.axes[5] == 65535;
            }
            stick.release(8);
            assert stick.buttons == 0 && stick.pov == -1;
        }
        GamepadState test = new GamepadState();
        test.copySettings(stick);
        test.map(10, 0, 0, 0, 0, 0, 0, 0, -1, 0);
        assert test.buttonCount() == 16 && test.buttons == 32768 && test.pov == -1;
        stick.flight = false;
        stick.map(11, 0, 0, 0, 0, 0, 0, 0, 1, -1);
        assert stick.buttons == 0 && stick.pov == 4500 && stick.buttonCount() == 12;
        stick.flight = true;
        stick.release(12);
        assert stick.pov == -1 && stick.buttonCount() == 16;

        s.map(5,.1,0,0,.1,.25,1,1023,1,-1);
        assert Arrays.equals(s.axes, new int[]{32768,32768,32768,32768,16384,65535});
        assert s.buttons == 1023 && s.pov == 4500;
        s.map(10,-1,0,1,0,0,0,0,0,0);
        assert s.axes[0] == 0 && s.axes[2] == 65535;
        s.map(15,1,-1,0,0,0,0,0,0,0);
        assert Math.abs(s.axes[0] - 55938) <= 1 && s.axes[0] + s.axes[1] == 65535;
        s.flight = s.triggerButtons = true;
        s.map(20,0,0,0,-1,.51,.49,0,0,0);
        assert s.axes[2] == 0 && s.buttons == 1024;
        s.map(1020,0,0,1,0,.41,.5,4,0,-1);
        assert s.axes[2] == 32768 && s.axes[3] == 65535 && s.buttons == 3076;
        s.map(1500,0,0,0,0,.39,.2,0,0,0);
        assert s.buttons == 0 && s.axes[2] == 32768;
        s.release(3000);
        assert s.axes[2] == 32768 && s.axes[3] == 32768 && s.pov == 65535;
        s.flight = false;
        s.map(3500,0,0,0,1,0,0,0,0,0);
        assert s.axes[3] == 65535;
        s.flight = true;
        s.release(4200);
        assert s.axes[2] == 32768;
        GamepadState preview = new GamepadState();
        preview.copySettings(s);
        preview.map(4300,0,0,0,1,0,0,0,0,0);
        assert !preview.advance(5300) && preview.axes[2] == 0;
        assert s.axes[2] == 32768;
        s.map(6000,0,0,0,-1,0,0,0,0,0);
        assert !s.advance(7000) && s.axes[2] == 65535;
        s.map(7100,0,0,0,1,0,0,0,0,0);
        s.release(9100);
        assert s.axes[2] == 0;
    }
}
