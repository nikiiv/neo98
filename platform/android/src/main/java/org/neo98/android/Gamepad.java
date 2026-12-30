// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.content.SharedPreferences;
import android.hardware.input.InputManager;
import android.os.Handler;
import android.os.SystemClock;
import android.view.InputDevice;
import android.view.InputEvent;
import android.view.KeyEvent;
import android.view.MotionEvent;

import java.util.ArrayList;

import static android.view.KeyEvent.*;
import static android.view.MotionEvent.*;

final class Gamepad implements InputManager.InputDeviceListener {
    private final MachineActivity host;
    private final SharedPreferences settings;
    private final InputManager input;
    private final Handler timer;
    private final GamepadState preview = new GamepadState();
    final GamepadState state = new GamepadState();
    boolean enabled;
    private String selected;
    private Integer active;
    private int keys, directions, hatX, hatY, navigation;
    private float x, y, rx, ry, lt, rt;
    private boolean digitalLeft, digitalRight;
    private int waiting, held;
    private boolean chord;
    private boolean testing;

    Gamepad(MachineActivity host, SharedPreferences settings) {
        this.host = host;
        this.settings = settings;
        open = () -> host.send("open");
        timer = new Handler(host.getMainLooper());
        input = host.getSystemService(InputManager.class);
        selected = settings.getString("padDevice", "");
        enabled = settings.getBoolean("padEnabled", false);
        state.flight = settings.getBoolean("padFlight", false);
        state.leftZone = settings.getInt("padLeft", 12);
        state.rightZone = settings.getInt("padRight", 12);
        state.threshold = settings.getInt("padThreshold", 50);
        state.hatButtons = settings.getBoolean("stickHatButtons", false);
        state.triggerButtons = settings.getBoolean(triggerKey(), state.flight);
        reconnect();
    }

    private String triggerKey() {
        return state.flight ? "stickButtons" : "padButtons";
    }

    void configure(boolean show, boolean flight, boolean triggers) {
        enabled = show;
        if (flight != state.flight) {
            state.flight = flight;
            state.triggerButtons = settings.getBoolean(triggerKey(), flight);
        } else state.triggerButtons = triggers;
        settings.edit().putBoolean("padEnabled", show).putBoolean("padFlight", flight)
                .putBoolean(triggerKey(), state.triggerButtons).apply();
        release();
    }

    void setHatButtons(boolean on) {
        state.hatButtons = on;
        settings.edit().putBoolean("stickHatButtons", on).apply();
        release();
    }

    void tune() {
        settings.edit().putInt("padLeft", state.leftZone).putInt("padRight", state.rightZone)
                .putInt("padThreshold", state.threshold).apply();
        refresh();
    }

    private static boolean controller(InputDevice d) {
        return d != null && !d.isVirtual() && (d.supportsSource(InputDevice.SOURCE_GAMEPAD)
                || d.supportsSource(InputDevice.SOURCE_JOYSTICK));
    }

    ArrayList<InputDevice> devices() {
        ArrayList<InputDevice> list = new ArrayList<>();
        for (int id : input.getInputDeviceIds()) {
            InputDevice device = input.getInputDevice(id);
            if (controller(device)) list.add(device);
        }
        return list;
    }

    String connection() {
        InputDevice device = active == null ? null : input.getInputDevice(active);
        if (device != null && controller(device)) return device.getName();
        return selected.isEmpty() ? "Press a controller button to connect" : "Waiting for selected controller";
    }

    void select(InputDevice device) {
        release();
        active = device.getId();
        selected = device.getDescriptor();
        settings.edit().putString("padDevice", selected).apply();
        host.panel.deviceChanged();
    }

    private void reconnect() {
        if (active == null && !selected.isEmpty()) {
            for (InputDevice device : devices()) {
                if (selected.equals(device.getDescriptor())) {
                    active = device.getId();
                    break;
                }
            }
        }
        release();
    }

    @Override public void onInputDeviceRemoved(int id) {
        if (active != null && active == id) {
            active = null;
            release();
        }
        host.panel.deviceChanged();
    }

    @Override public void onInputDeviceAdded(int id) {
        if (active == null) reconnect();
        host.panel.deviceChanged();
    }

    @Override public void onInputDeviceChanged(int id) {
        if (active != null && active == id) {
            InputDevice device = input.getInputDevice(id);
            if (!controller(device) || !selected.equals(device.getDescriptor())) onInputDeviceRemoved(id);
        }
        if (active == null) onInputDeviceAdded(id);
    }

    void resume() {
        input.registerInputDeviceListener(this, timer);
        active = null;
        reconnect();
    }

    void pause() {
        input.unregisterInputDeviceListener(this);
        release();
    }

    GamepadState display() {
        return testing ? preview : state;
    }

    void test(boolean on) {
        testing = on;
        if (on) preview.copySettings(state);
        release();
    }

    void release() {
        timer.removeCallbacksAndMessages(null);
        waiting = held = keys = directions = navigation = hatX = hatY = 0;
        chord = digitalLeft = digitalRight = false;
        x = y = rx = ry = lt = rt = 0;
        long now = SystemClock.uptimeMillis();
        state.release(now);
        if (testing) {
            preview.release(now);
            host.panel.readout();
        }
        host.publish(state, enabled);
    }

    private final Runnable tick = () -> {
        if (display().advance(SystemClock.uptimeMillis())) schedule();
        output();
    };

    private void schedule() {
        timer.postDelayed(tick, 16);
    }

    private void output() {
        if (host.panel.isShowing()) host.panel.readout();
        else host.publish(state, enabled);
    }

    private void refresh() {
        timer.removeCallbacks(tick);
        // D-pad and A/B in the panel only navigate. Axis samples while
        // editing settings must not integrate into the saved flight throttle.
        if (!testing && (host.panel.isShowing() || !enabled)) return;
        GamepadState target = display();
        long now = SystemClock.uptimeMillis();
        target.map(now, x, y, rx, ry, digitalLeft ? 1 : lt,
                digitalRight ? 1 : rt, keys, horizontal(), vertical());
        if (target.flight && target.advance(now))
            schedule();
        output();
    }

    // View and Menu remain usable separately. Delay the first press briefly
    // and swallow both until release if the user attempts the menu chord.
    private final Runnable open;
    private final Runnable pass = () -> {
        keys |= waiting;
        waiting = 0;
        refresh();
    };

    private void shortcut(int bit, boolean down) {
        if (down) {
            held |= bit;
            if (held == 192) {
                chord = true;
                timer.removeCallbacks(pass);
                waiting = 0;
                keys &= ~192;
                timer.postDelayed(open, 500);
            } else if (!chord && (!host.panel.isShowing() || testing)) {
                waiting = bit;
                timer.postDelayed(pass, 100);
            }
        } else {
            held &= ~bit;
            timer.removeCallbacks(open);
            if (held == 0) chord = false;
            if ((waiting & bit) != 0) {
                timer.removeCallbacks(pass);
                waiting = 0;
                keys |= bit;
                timer.postDelayed(() -> {
                    if ((held & bit) == 0) {
                        keys &= ~bit;
                        refresh();
                    }
                }, 50);
            } else keys &= ~bit;
        }
    }

    private int horizontal() {
        return (directions & 12) == 0 ? hatX : ((directions >> 3) & 1) - ((directions >> 2) & 1);
    }

    private int vertical() {
        return (directions & 3) == 0 ? hatY : ((directions >> 1) & 1) - (directions & 1);
    }

    private static int button(int code) {
        switch (code) {
        case KEYCODE_BUTTON_A: return 1;
        case KEYCODE_BUTTON_B: return 2;
        case KEYCODE_BUTTON_X: return 4;
        case KEYCODE_BUTTON_Y: return 8;
        case KEYCODE_BUTTON_L1: return 16;
        case KEYCODE_BUTTON_R1: return 32;
        case KEYCODE_BUTTON_SELECT: case KEYCODE_BACK: return 64;
        case KEYCODE_BUTTON_START: return 128;
        case KEYCODE_BUTTON_THUMBL: return 256;
        case KEYCODE_BUTTON_THUMBR: return 512;
        default: return 0;
        }
    }

    private static boolean has(InputDevice device, int axis) {
        return device != null && device.getMotionRange(axis, InputDevice.SOURCE_JOYSTICK) != null;
    }

    private static float trigger(MotionEvent event, int primary, int alias) {
        int axis = has(event.getDevice(), primary) ? primary : alias;
        InputDevice.MotionRange range = event.getDevice() == null ? null :
                event.getDevice().getMotionRange(axis, InputDevice.SOURCE_JOYSTICK);
        if (range == null) return Math.max(event.getAxisValue(primary), event.getAxisValue(alias));
        return (event.getAxisValue(axis) - range.getMin()) / range.getRange();
    }

    private void motion(MotionEvent event) {
        InputDevice device = event.getDevice();
        x = event.getAxisValue(AXIS_X);
        y = event.getAxisValue(AXIS_Y);
        boolean useRx = !has(device, AXIS_Z) && has(device, AXIS_RX);
        rx = event.getAxisValue(useRx ? AXIS_RX : AXIS_Z);
        ry = event.getAxisValue(useRx ? AXIS_RY : AXIS_RZ);
        lt = trigger(event, AXIS_LTRIGGER, AXIS_BRAKE);
        rt = trigger(event, AXIS_RTRIGGER, AXIS_GAS);
        hatX = Math.round(event.getAxisValue(AXIS_HAT_X));
        hatY = Math.round(event.getAxisValue(AXIS_HAT_Y));
    }

    // HAT axes have no Android key repeat. Use the same cadence for buttons
    // and axes, and never repeat activation, page changes or a held shoulder.
    private final Runnable repeat = new Runnable() {
        @Override public void run() {
            if (!host.panel.isShowing() || !host.panel.getWindow().getDecorView().hasWindowFocus()) return;
            host.panel.navigate(navigation);
            timer.postDelayed(this, 100);
        }
    };

    void stopRepeat() {
        timer.removeCallbacks(repeat);
    }

    boolean handle(InputEvent event) {
        InputDevice device = event.getDevice();
        if (!event.isFromSource(InputDevice.SOURCE_JOYSTICK) &&
                !event.isFromSource(InputDevice.SOURCE_GAMEPAD) &&
                !(event instanceof KeyEvent && controller(device))) return false;
        int code = event instanceof KeyEvent ? ((KeyEvent)event).getKeyCode() : 0;
        if (code == KEYCODE_BUTTON_MODE) return false;
        if (event instanceof KeyEvent && button(code) == 0 &&
                code != KEYCODE_BUTTON_L2 && code != KEYCODE_BUTTON_R2 &&
                (code < KEYCODE_DPAD_UP || code > KEYCODE_DPAD_RIGHT)) return false;
        if (active == null && (selected.isEmpty() ||
                (device != null && selected.equals(device.getDescriptor())))) {
            if (controller(device)) select(device);
            else active = event.getDeviceId();
        }
        if (active == null || active != event.getDeviceId()) return true;
        boolean menu = host.panel.isShowing();
        int old = keys;
        if (event instanceof MotionEvent) {
            if (((MotionEvent)event).getActionMasked() == ACTION_CANCEL) {
                release();
                return true;
            }
            motion((MotionEvent)event);
        } else {
            KeyEvent key = (KeyEvent)event;
            if (key.getRepeatCount() > 0 && !key.isCanceled()) return true;
            boolean down = key.getAction() == KeyEvent.ACTION_DOWN && !key.isCanceled();
            int bit = button(code);
            if (bit == 64 || bit == 128) shortcut(bit, down);
            else if (code == KEYCODE_BUTTON_L2) {
                if (!has(device, AXIS_LTRIGGER) && !has(device, AXIS_BRAKE)) digitalLeft = down;
            } else if (code == KEYCODE_BUTTON_R2) {
                if (!has(device, AXIS_RTRIGGER) && !has(device, AXIS_GAS)) digitalRight = down;
            } else if (code >= KEYCODE_DPAD_UP && code <= KEYCODE_DPAD_RIGHT) {
                int mask = 1 << (code - KEYCODE_DPAD_UP);
                directions = down ? directions | mask : directions & ~mask;
            } else keys = down ? keys | bit : keys & ~bit;
        }
        refresh();
        if (menu && testing) {
            if ((old & ~keys & 2) != 0) host.panel.navigate(KEYCODE_ESCAPE);
        } else if (menu) {
            int dx = horizontal(), dy = vertical();
            int nav = dy != 0 ? (dy < 0 ? KEYCODE_DPAD_UP : KEYCODE_DPAD_DOWN) :
                    dx != 0 ? (dx < 0 ? KEYCODE_DPAD_LEFT : KEYCODE_DPAD_RIGHT) : 0;
            int pressed = keys & ~old;
            int action = nav != navigation ? nav : 0;
            navigation = nav;
            if ((pressed & 16) != 0) action = KEYCODE_BUTTON_L1;
            if ((pressed & 32) != 0) action = KEYCODE_BUTTON_R1;
            if ((pressed & 1) != 0) action = KEYCODE_ENTER;
            if ((pressed & 2) != 0) action = KEYCODE_ESCAPE;
            if (action != 0 || nav == 0) stopRepeat();
            if (action == KEYCODE_DPAD_UP || action == KEYCODE_DPAD_DOWN)
                timer.postDelayed(repeat, 400);
            if (action != 0) host.panel.navigate(action);
        }
        return true;
    }
}
