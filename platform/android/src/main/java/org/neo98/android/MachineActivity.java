// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.app.NativeActivity;
import android.content.Intent;
import android.os.Binder;
import android.os.Process;
import android.content.SharedPreferences;
import android.os.Bundle;
import android.window.OnBackInvokedDispatcher;
import android.widget.Toast;

// The native worker owns guest state. Android owns the input settings,
// the mounted-path preferences and all the views.
public final class MachineActivity extends NativeActivity {
    boolean launchFps;
    java.util.EnumSet<SystemOption> launchOptions;
    private long peer;
    private final Binder lifetime = new Binder();
    private SharedPreferences settings;
    MachinePanel panel;
    Gamepad pad;

    private static native void publishPad(long peer, boolean enabled, boolean flight,
            int buttons, int pov, int pressed, int[] axes);

    void publish(GamepadState state, boolean enabled) {
        if (peer != 0) publishPad(peer, enabled, state.flight, state.buttonCount(),
                state.pov, state.buttons, state.axes);
    }

    @Override public boolean dispatchKeyEvent(android.view.KeyEvent event) {
        return (pad != null && pad.handle(event)) || super.dispatchKeyEvent(event);
    }

    @Override public boolean dispatchGenericMotionEvent(android.view.MotionEvent event) {
        return (pad != null && pad.handle(event)) || super.dispatchGenericMotionEvent(event);
    }

    WirelessNetworks wireless;

    private static native void publishWifi(long peer, boolean power, int ip, int speed,
            String message, String[] names, int[] signals, int[] flags);

    void publish(boolean power, int ip, int speed, String message, String[] names, int[] signals, int[] flags) {
        if (peer != 0) publishWifi(peer, power, ip, speed, message, names, signals, flags);
    }

    void networkChanged() {
        if (panel != null) panel.networkChanged();
    }

    private static native void command(long peer, String action, String path, boolean flag);

    @Override protected void onCreate(Bundle state) {
        settings = getSharedPreferences("controls", MODE_PRIVATE);
        super.onCreate(state);
        if (peer == 0) return; // Native smoke probes.
        wireless = new WirelessNetworks(this);
        panel = new MachinePanel(this, settings);
        pad = new Gamepad(this, settings);
        getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                OnBackInvokedDispatcher.PRIORITY_DEFAULT, () -> send("open"));
    }

    // Read once from ANativeActivity_onCreate. Restart overrides only this boot.
    private String[] configuration(boolean defaultFps, boolean defaultHigh) {
        launchFps = defaultFps;
        launchOptions = SystemOption.read(settings, defaultHigh);
        java.util.StringJoiner enabled = new java.util.StringJoiner(" ");
        for (SystemOption option : launchOptions) enabled.add(option.key);
        int boot = getIntent().getIntExtra("boot", 0);
        getIntent().removeExtra("boot");
        String restore = getIntent().getStringExtra("restore");
        getIntent().removeExtra("restore");
        return new String[]{Integer.toString(boot), settings.getString("drive", ""),
                settings.getString("disc", ""), Boolean.toString(settings.getBoolean("readonly", false)),
                Boolean.toString(settings.getBoolean("focus", true)),
                Boolean.toString(settings.getBoolean("shortcut", true)),
                Boolean.toString(settings.getBoolean("fps", launchFps)),
                Boolean.toString(settings.getBoolean("online", true)),
                Boolean.toString(settings.getBoolean("lan", false)),
                Boolean.toString(settings.getBoolean("wifi", false)),
                Boolean.toString(launchOptions.contains(SystemOption.RESOLUTION)), restore == null ? "" : restore,
                launchOptions.contains(SystemOption.CACHE) ? getCacheDir().getAbsolutePath() : "", enabled.toString()};
    }

    void send(String action) { send(action, "", false); }
    void send(String action, String path, boolean value) {
        if (peer != 0) command(peer, action, path, value);
    }

    private void update(String event, String text, boolean value) {
        runOnUiThread(() -> {
            if (isFinishing() || isDestroyed() || panel == null) return;
            if (event.equals("restart")) {
                panel.close();
                Bundle extras = new Bundle();
                extras.putBinder("lifetime", lifetime);
                extras.putInt("boot", !text.isEmpty() ? 3 : value ? 2 : 1);
                if (!text.isEmpty()) extras.putString("restore", text);
                startActivity(new Intent(this, RestartActivity.class).putExtras(extras));
                finish();
            } else if (event.equals("wifiScan")) {
                wireless.refresh(true);
            } else if (event.equals("wifiSettings")) {
                if (hasWindowFocus()) wireless.settings();
            } else if (event.equals("notice")) {
                Toast.makeText(this, text, Toast.LENGTH_LONG).show();
            } else {
                panel.update(event, text, value);
            }
        });
    }

    @Override protected void onResume() {
        super.onResume();
        if (pad != null) pad.resume();
        if (wireless != null) wireless.resume(settings.getBoolean("wifi", false));
    }

    @Override protected void onPause() {
        if (pad != null) pad.pause();
        if (wireless != null) wireless.pause();
        super.onPause();
    }

    @Override public void onRequestPermissionsResult(int code, String[] names, int[] results) {
        super.onRequestPermissionsResult(code, names, results);
        if (wireless != null && code == WirelessNetworks.LOCATION) wireless.refresh(true);
    }

    @Override public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        if (!focused && pad != null) pad.release();
        send("focus", "", focused);
    }

    @Override protected void onDestroy() {
        boolean guest = peer != 0;
        peer = 0;
        if (panel != null) panel.close();
        if (wireless != null) wireless.pause();
        super.onDestroy(); // NativeActivity has now joined the guest worker.
        // The guest runtime caches volumes and USER state for process life.
        if (guest && isFinishing()) Process.killProcess(Process.myPid());
    }
}
