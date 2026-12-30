// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.drawable.Drawable;
import android.os.Bundle;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.widget.SeekBar;
import android.view.View;
import android.view.ViewGroup;
import android.widget.CheckBox;
import android.widget.TextView;

import static android.view.KeyEvent.*;

// Standalone instrumentation. No guest or storage access.
public final class PanelTest extends Instrumentation {
    static { System.loadLibrary("panel"); }
    private static native boolean received(String command, boolean flag);
    private MachinePanel panel;

    @Override public void onCreate(Bundle args) { start(); }

    @Override public void onStart() {
        Bundle result = new Bundle();
        try {
            getTargetContext().getSharedPreferences("controls", 0).edit().clear().commit();
            MachineActivity host = (MachineActivity) startActivitySync(
                    new Intent(getTargetContext(), MachineActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
            panel = host.panel;
            ui(this::verify);
            ui(this::open);
            waitForIdleSync();
            ui(this::navigation);
            verifyRepeat();
            // Capture only the test dialog, never other apps or the device display.
            ui(this::open);
            waitForIdleSync();
            ui(() -> {
                focused("Restart…");
                capture("Operations");
            });
            for (String page : new String[]{"Input", "Drives", "Gaming", "System"}) {
                ui(() -> click(page));
                waitForIdleSync();
                ui(() -> capture(page));
            }
            snapshot("Scrolled", () -> {
                for (int i = 0; i < 20; ++i) press(KEYCODE_DPAD_DOWN);
                focused(SystemOption.POLLS.label);
            });
            snapshot("Adjust", () -> {
                click("Gaming");
                for (int i = 0; i < 5; ++i) press(KEYCODE_DPAD_DOWN);
                press(KEYCODE_BUTTON_A, KEYCODE_DPAD_RIGHT);
                require("Left dead zone   ← 13% →");
            });
            snapshot("Slots", () -> {
                press(KEYCODE_BUTTON_B);
                click("Save states");
                press(KEYCODE_DPAD_RIGHT, KEYCODE_DPAD_DOWN);
                focused("Load 4");
            });
            snapshot("Confirm", () -> {
                press(KEYCODE_DPAD_LEFT, KEYCODE_BUTTON_A);
                focused("Cancel");
            });
            ui(panel::close);
            result.putString("result", "PANEL PASS");
            finish(Activity.RESULT_OK, result);
        } catch (Throwable failure) {
            result.putString("failure", android.util.Log.getStackTraceString(failure));
            finish(Activity.RESULT_CANCELED, result);
        }
    }

    // Report failed assertions through the instrumentation result, including
    // assertions on the UI thread, instead of killing the activity process.
    private void ui(Runnable action) {
        Throwable[] error = new Throwable[1];
        runOnMainSync(() -> {
            try { action.run(); }
            catch (Throwable failure) { error[0] = failure; }
        });
        if (error[0] != null) throw new AssertionError(error[0]);
    }

    private void snapshot(String name, Runnable setup) {
        ui(setup);
        waitForIdleSync();
        ui(() -> {
            View focus = panel.getWindow().getCurrentFocus();
            android.graphics.Rect visible = new android.graphics.Rect();
            if (focus == null || !focus.getLocalVisibleRect(visible) || visible.height() < focus.getHeight())
                throw new AssertionError("Offscreen focus in " + name);
            capture(name);
        });
    }

    private void capture(String page) {
        View view = panel.getWindow().getDecorView();
        // Layout can finish before the checkbox transition finishes.
        view.jumpDrawablesToCurrentState();
        if (page.equals("System") && !((CheckBox)require(SystemOption.CACHE.label)).isChecked())
            throw new AssertionError("Cache preference not restored");
        Bitmap image = Bitmap.createBitmap(view.getWidth(), view.getHeight(), Bitmap.Config.ARGB_8888);
        view.draw(new Canvas(image));
        try (java.io.FileOutputStream file = getTargetContext().openFileOutput(page + ".png", 0)) {
            if (!image.compress(Bitmap.CompressFormat.PNG, 100, file)) throw new AssertionError(page);
        } catch (java.io.IOException error) {
            throw new AssertionError(error);
        } finally {
            image.recycle();
        }
    }

    private static TextView find(View v, String text) {
        if (v.getVisibility() != View.VISIBLE) return null;
        if (v instanceof TextView && text.contentEquals(((TextView)v).getText())) return (TextView)v;
        if (v instanceof ViewGroup) {
            ViewGroup group = (ViewGroup)v;
            for (int i = 0; i < group.getChildCount(); ++i) {
                TextView match = find(group.getChildAt(i), text);
                if (match != null) return match;
            }
        }
        return null;
    }

    private TextView find(String name) { return find(panel.getWindow().getDecorView(), name); }
    private TextView require(String name) {
        TextView row = find(name);
        if (row == null) throw new AssertionError("Missing " + name);
        return row;
    }
    private void absent(String name) {
        if (find(name) != null) throw new AssertionError("Unexpected " + name);
    }
    private void click(String name) {
        TextView row = require(name);
        if (!row.isEnabled() || !row.performClick()) throw new AssertionError("Cannot click " + name);
    }
    private void expect(String action, boolean flag) {
        if (!received(action, flag)) throw new AssertionError("Missing command " + action + " " + flag);
    }
    private void open() { panel.update("open", "", false); }

    // Inject through the real dialog and Gamepad, including button releases.
    private void press(int... keys) {
        for (int key : keys) {
            for (int action : new int[]{ACTION_DOWN, ACTION_UP})
                panel.dispatchKeyEvent(new KeyEvent(0, 0, action, key, 0, 0, -1, 0, 0, InputDevice.SOURCE_GAMEPAD));
        }
    }

    private void focused(String name) {
        View focus = panel.getWindow().getCurrentFocus();
        if (focus != require(name) || focus.getForeground() == null ||
                ((TextView)focus).getCurrentTextColor() != android.graphics.Color.WHITE)
            throw new AssertionError("Expected focus on " + name + ", got " +
                    (focus instanceof TextView ? ((TextView)focus).getText() : focus));
    }

    private void checkTab(String name, boolean selected) {
        TextView tab = require(name);
        if (tab.isSelected() != selected || tab.isFocusable() || tab.getForeground() != null ||
                tab.getCurrentTextColor() != Color.BLACK || tab.getTypeface().isBold() != selected)
            throw new AssertionError("Ambiguous tab selection: " + name);
        // Inspect the rendered edges even when the new page has not been laid out yet.
        Drawable face = tab.getBackground().getConstantState().newDrawable();
        Bitmap image = Bitmap.createBitmap(64, 64, Bitmap.Config.ARGB_8888);
        face.setBounds(0, 0, 64, 64);
        face.draw(new Canvas(image));
        float vertical = Color.luminance(image.getPixel(32, 0)) - Color.luminance(image.getPixel(32, 63));
        float horizontal = Color.luminance(image.getPixel(0, 32)) - Color.luminance(image.getPixel(63, 32));
        image.recycle();
        if (selected ? vertical >= 0 || horizontal >= 0 : vertical <= 0 || horizontal <= 0)
            throw new AssertionError("Expected " + (selected ? "pressed " : "raised ") + name);
    }

    private void checkNavigation(String tab, String page, String inactive) {
        checkTab(tab, true);
        checkTab("Gaming", false);
        checkTab(page, true);
        checkTab(inactive, false);
    }

    private void navigation() {
        focused("Restart…");
        checkNavigation("Machine", "Operations", "Drives");
        press(KEYCODE_DPAD_UP, KEYCODE_BUTTON_A, KEYCODE_BUTTON_R1, KEYCODE_DPAD_RIGHT);
        focused("Cancel");
        absent("Machine");
        press(KEYCODE_DPAD_DOWN);
        focused("Restart");
        press(KEYCODE_BUTTON_B);
        focused("Restart…");
        press(KEYCODE_DPAD_RIGHT, KEYCODE_DPAD_DOWN);
        checkNavigation("Machine", "Input", "Operations");
        focused("Send Ctrl+Alt+Delete");
        press(KEYCODE_DPAD_RIGHT, KEYCODE_DPAD_LEFT);
        focused("Send Ctrl+Alt+Delete");
        press(KEYCODE_BUTTON_R1, KEYCODE_BUTTON_L1);
        focused("Send Ctrl+Alt+Delete");
        press(KEYCODE_DPAD_LEFT, KEYCODE_DPAD_LEFT);
        require("Coming soon");
        press(KEYCODE_DPAD_RIGHT);
        focused("Restart…");
        panel.dispatchKeyEvent(new KeyEvent(0, 0, ACTION_DOWN, KEYCODE_TAB, 0, META_CTRL_ON));
        focused("Select controller…");
        press(KEYCODE_BUTTON_A, KEYCODE_BUTTON_L1);
        focused("Back");
        press(KEYCODE_BUTTON_B);
        for (int i = 0; i < 5; ++i) press(KEYCODE_DPAD_DOWN);
        int initial = panel.host.pad.state.leftZone;
        press(KEYCODE_DPAD_RIGHT);
        require("Coming soon");
        press(KEYCODE_DPAD_LEFT, KEYCODE_BUTTON_A, KEYCODE_DPAD_RIGHT, KEYCODE_BUTTON_R1, KEYCODE_DPAD_DOWN);
        SeekBar slider = (SeekBar)panel.getWindow().getCurrentFocus();
        if (slider.getProgress() != initial + 1 || panel.host.pad.state.leftZone != initial)
            throw new AssertionError("Slider changed before apply");
        press(KEYCODE_BUTTON_B);
        if (slider.getProgress() != initial) throw new AssertionError("Slider cancel");
        press(KEYCODE_BUTTON_A, KEYCODE_DPAD_RIGHT, KEYCODE_BUTTON_A);
        if (panel.host.pad.state.leftZone != initial + 1) throw new AssertionError("Slider apply");
        press(KEYCODE_BUTTON_A, KEYCODE_DPAD_LEFT, KEYCODE_BUTTON_A);
        panel.dispatchKeyEvent(new KeyEvent(0, 0, ACTION_DOWN, KEYCODE_TAB, 0, META_CTRL_ON | META_SHIFT_ON));
        focused("Restart…");
        panel.update("stateLab", "1,0,-1,4,0,0,0,0,0,0", false);
        press(KEYCODE_BUTTON_L1, KEYCODE_DPAD_RIGHT, KEYCODE_DPAD_DOWN);
        focused("Load 4");
        press(KEYCODE_DPAD_DOWN);
        focused("Load 4");
        press(KEYCODE_DPAD_LEFT, KEYCODE_BUTTON_A, KEYCODE_BUTTON_L1, KEYCODE_DPAD_RIGHT);
        focused("Cancel");
        press(KEYCODE_BUTTON_B);
        focused("Save 4");
        press(KEYCODE_DPAD_UP, KEYCODE_DPAD_RIGHT);
        focused("Save 3");
        press(KEYCODE_BUTTON_L1, KEYCODE_DPAD_DOWN, KEYCODE_DPAD_DOWN, KEYCODE_DPAD_DOWN);
        focused(SystemOption.BATCH.label);
        press(KEYCODE_BUTTON_A, KEYCODE_DPAD_DOWN);
        focused(SystemOption.BINDINGS.label);
        press(KEYCODE_DPAD_UP, KEYCODE_BUTTON_A, KEYCODE_DPAD_RIGHT);
        checkNavigation("System", "CPU", "Video");
        focused(SystemOption.EXITS.label);
        press(KEYCODE_DPAD_LEFT);
        focused(SystemOption.BATCH.label);
        press(KEYCODE_BUTTON_B);
        if (panel.isShowing()) throw new AssertionError("B did not close the panel");
    }

    private void hat(int y) {
        MotionEvent.PointerProperties pointer = new MotionEvent.PointerProperties();
        pointer.id = 0;
        MotionEvent.PointerCoords axes = new MotionEvent.PointerCoords();
        axes.setAxisValue(MotionEvent.AXIS_HAT_Y, y);
        MotionEvent event = MotionEvent.obtain(0, 0, MotionEvent.ACTION_MOVE, 1,
                new MotionEvent.PointerProperties[]{pointer}, new MotionEvent.PointerCoords[]{axes},
                0, 0, 1, 1, -1, 0, InputDevice.SOURCE_JOYSTICK, 0);
        panel.dispatchGenericMotionEvent(event);
        event.recycle();
    }

    private void verifyRepeat() {
        ui(this::open);
        waitForIdleSync();
        // The activity releases gamepad state as focus moves to the dialog.
        boolean[] ready = new boolean[1];
        for (int i = 0; i < 100 && !ready[0]; ++i) {
            ui(() -> ready[0] = panel.getWindow().getDecorView().hasWindowFocus());
            if (!ready[0]) android.os.SystemClock.sleep(30);
        }
        ui(() -> {
            if (!ready[0]) throw new AssertionError("Dialog did not gain window focus");
            hat(1);
            focused("Restart in safe mode…");
        });
        View[] released = new View[1];
        for (int i = 0; i < 100 && released[0] == null; ++i) {
            android.os.SystemClock.sleep(30);
            ui(() -> {
                if (!require("Restart in safe mode…").isFocused()) {
                    hat(0);
                    released[0] = panel.getWindow().getCurrentFocus();
                }
            });
        }
        if (released[0] == null) throw new AssertionError("No HAT repeat");
        android.os.SystemClock.sleep(250);
        ui(() -> {
            if (!released[0].isFocused()) throw new AssertionError("HAT repeat after release");
        });
    }

    private void verify() {
        open();
        absent("Save states");
        for (boolean lab : new boolean[]{false, true}) {
            if (lab) panel.update("stateLab", "1,0,0,0,0,0,0,0,0,0", false);
            for (boolean safe : new boolean[]{false, true}) {
                open();
                require("Write crash report");
                require("Pause");
                absent("Mount image or folder…");
                click(safe ? "Restart in safe mode…" : "Restart…");
                require(safe ? "Restart in safe mode?" : "Restart Windows?");
                click("Restart");
                expect("boot", safe);
            }
            open();
            click("Write crash report");
            expect("report", false);
            panel.update("report", "synthetic", false);
            click("Pause");
            expect("pause", false);
            click("Paused · Tap to resume");
            expect("resume", false);
            open();
            click("Shut down Windows…");
            expect("shutdown", false);
            open();
            click("Input");
            if (require("Release mouse").isEnabled()) throw new AssertionError("Mouse not captured");
            click("Open menu with Ctrl+Alt+M");
            expect("shortcut", false);
            click("Open menu with Ctrl+Alt+M");
            expect("shortcut", true);
            click("Send Alt+F4");
            expect("closeApp", false);
            panel.update("open", "captured", false);
            click("Input");
            click("Release mouse");
            expect("release", false);
            open();
            click("Input");
            click("Send Ctrl+Alt+Delete");
            expect("delete", false);
            open();
            click("Drives");
            require("Choose folder…");
            require("Mount image or folder…");
            panel.update("drive", "/synthetic/folder", true);
            panel.update("disc", "/synthetic/disc.iso", false);
            click("Eject CD-ROM");
            expect("disc", true);
            panel.update("disc", "", false);
            click("Return to Internal D:");
            expect("drive", false);
            panel.update("drive", "", false);
            click("View");
            require("Coming soon");
            panel.navigate(KeyEvent.KEYCODE_BUTTON_R1);
            require("Select controller…");
            click("DOS");
            require("Coming soon");
            click("Gamepad");
            require("Select controller…");
            click("Gamepad   →   Switch to Flight Stick");
            click("Flight Stick   →   Switch to Gamepad");
            panel.navigate(KeyEvent.KEYCODE_BUTTON_R1);
            require("Internet connected");
        }
        click("Machine");
        panel.navigate(KeyEvent.KEYCODE_BUTTON_L1);
        for (int i = 1; i <= 10; ++i) {
            require("Save " + i);
            if (require("Load " + i).isEnabled() != (i == 1)) throw new AssertionError("Slot " + i);
        }
        click("Load 1");
        expect("loadState", false);
        open();
        click("Save states");
        click("Save 10");
        expect("saveState", false);
        open();
        click("System");
        click("Video");
        click("Show FPS counter");
        expect("fps", true);
        click("Show FPS counter");
        expect("fps", false);
        final String restart = "Restart Windows to apply…";
        for (SystemOption option : SystemOption.values()) {
            if (option == SystemOption.EXITS) click("CPU");
            CheckBox row = (CheckBox)require(option.label);
            boolean initial = row.isChecked();
            if (initial != panel.host.launchOptions.contains(option)) throw new AssertionError(option.label);
            absent(restart);
            click(option.label);
            if (row.isChecked() == initial) throw new AssertionError(option.label);
            require(restart);
            if (option == SystemOption.BATCH && require(SystemOption.SETS.label).isEnabled())
                throw new AssertionError("Unmasked dependent switch");
            click(option.label);
            absent(restart);
        }
        click("Video");
        click(SystemOption.RESOLUTION.label);
        click("CPU");
        click(restart);
        click("Restart");
        expect("boot", false);
        open();
        click("System");
        click("Video");
        click(SystemOption.RESOLUTION.label);
        absent(restart);
        panel.close();
    }
}
