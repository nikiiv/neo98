// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.os.Bundle;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.CheckBox;
import android.widget.TextView;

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
            runOnMainSync(this::verify);
            // Capture only the test dialog, never other apps or the device display.
            runOnMainSync(this::open);
            for (String page : new String[]{"Operations", "Input", "Drives", "Gaming", "System"}) {
                runOnMainSync(() -> click(page));
                waitForIdleSync();
                runOnMainSync(() -> capture(page));
            }
            runOnMainSync(panel::close);
            result.putString("result", "PANEL PASS");
            finish(Activity.RESULT_OK, result);
        } catch (Throwable failure) {
            result.putString("failure", android.util.Log.getStackTraceString(failure));
            finish(Activity.RESULT_CANCELED, result);
        }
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
            panel.navigate(KeyEvent.KEYCODE_DPAD_RIGHT);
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
        panel.navigate(KeyEvent.KEYCODE_DPAD_LEFT);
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
