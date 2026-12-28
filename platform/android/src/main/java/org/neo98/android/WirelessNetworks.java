// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.Manifest;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.location.LocationManager;
import android.net.wifi.ScanResult;
import android.net.wifi.WifiInfo;
import android.net.wifi.WifiManager;
import android.provider.Settings;

import java.util.LinkedHashMap;
import java.util.Map;

// Only expose Android's foreground Wi-Fi inventory to the Windows host
// device service when the owner has opted in. Android owns the credentials.
final class WirelessNetworks {
    static final int LOCATION = 42;
    // Values of AH_NetworkFlags in src/host_devices_abi.h.
    private static final int ACTIVE = 1, SECURE = 4, ENTERPRISE = 8, SAE = 16, WEP = 32;
    private static final int LIMIT = 64;
    private final MachineActivity host;
    private final WifiManager radio;
    private boolean foreground, enabled, registered;
    private String detail = "";
    private final WifiManager.ScanResultsCallback callback = new WifiManager.ScanResultsCallback() {
        @Override public void onScanResultsAvailable() { refresh(false); }
    };

    WirelessNetworks(MachineActivity host) {
        this.host = host;
        radio = host.getApplicationContext().getSystemService(WifiManager.class);
    }

    private boolean precise() {
        return host.checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) ==
                PackageManager.PERMISSION_GRANTED;
    }

    String summary() {
        if (!enabled) return "Enable Wi-Fi in Windows to list nearby networks in the Windows tray.";
        return detail;
    }

    void resume(boolean expose) {
        foreground = true;
        enabled = expose;
        if (expose) refresh(true);
    }

    private void stopWatching() {
        if (registered) radio.unregisterScanResultsCallback(callback);
        registered = false;
    }

    void pause() {
        foreground = false;
        stopWatching();
    }

    void enable(boolean on) {
        enabled = on;
        if (!on) {
            stopWatching();
            detail = "";
        } else if (radio != null && !precise()) {
            host.requestPermissions(new String[]{Manifest.permission.ACCESS_COARSE_LOCATION,
                    Manifest.permission.ACCESS_FINE_LOCATION}, LOCATION);
        }
        // The guest worker asks for a refresh after enabling the provider.
        host.networkChanged();
    }

    void settings() {
        Intent panel = new Intent(Settings.Panel.ACTION_WIFI);
        if (panel.resolveActivity(host.getPackageManager()) == null)
            panel = new Intent(Settings.ACTION_WIFI_SETTINGS);
        host.startActivity(panel);
    }

    private void unavailable(boolean on, String message) {
        stopWatching();
        detail = message;
        host.publish(on, 0, 0, message, new String[0], new int[0], new int[0]);
        host.networkChanged();
    }

    private static int security(String caps) {
        int flags = 0;
        if (caps.contains("WEP")) flags |= SECURE | WEP;
        if (caps.contains("SAE")) flags |= SECURE | SAE;
        if (caps.contains("EAP")) flags |= SECURE | ENTERPRISE;
        if (caps.contains("PSK") || caps.contains("WAPI") || caps.contains("DPP")) flags |= SECURE;
        return flags;
    }

    // startScan is rate limited. Refresh from the system cache immediately,
    // then publish again when any foreground scan completes.
    @SuppressWarnings("deprecation")
    void refresh(boolean scan) {
        if (!enabled || !foreground) return;
        if (radio == null) {
            unavailable(false, "This device has no Wi-Fi adapter.");
            return;
        }
        try {
            if (!radio.isWifiEnabled()) {
                unavailable(false, "Turn on Wi-Fi in Android settings.");
                return;
            }
            if (!precise()) {
                unavailable(true, "Allow precise location for nearby Wi-Fi networks.");
                return;
            }
            if (!host.getSystemService(LocationManager.class).isLocationEnabled()) {
                unavailable(true, "Turn on Android Location to see wireless networks.");
                return;
            }
            if (!registered) {
                radio.registerScanResultsCallback(host.getMainExecutor(), callback);
                registered = true;
            }
            if (scan) radio.startScan();
            WifiInfo connection = radio.getConnectionInfo();
            String active = connection == null ? "" : connection.getSSID();
            if (active == null || active.equals(WifiManager.UNKNOWN_SSID)) active = "";
            if (active.length() >= 2 && active.startsWith("\"") && active.endsWith("\""))
                active = active.substring(1, active.length() - 1);

            // One row per SSID. Keep the strongest access point and place
            // the active connection first even if it missed the latest scan.
            Map<String, ScanResult> visible = new LinkedHashMap<>();
            if (!active.isEmpty()) visible.put(active, null);
            for (ScanResult result : radio.getScanResults()) {
                if (result.getWifiSsid() == null) continue;
                String name = new String(result.getWifiSsid().getBytes(), java.nio.charset.StandardCharsets.UTF_8);
                if (name.isEmpty() || name.indexOf(0) >= 0) continue;
                ScanResult old = visible.get(name);
                if (old == null || old.level < result.level) visible.put(name, result);
            }
            int size = Math.min(LIMIT, visible.size());
            String[] names = new String[size];
            int[] signals = new int[size], flags = new int[size];
            int i = 0;
            for (Map.Entry<String, ScanResult> row : visible.entrySet()) {
                if (i == size) break;
                names[i] = row.getKey();
                ScanResult point = row.getValue();
                boolean connected = names[i].equals(active);
                int rssi = connected ? connection.getRssi() : point.level;
                signals[i] = Math.max(0, Math.min(100, 2 * (rssi + 100)));
                flags[i] = (connected ? ACTIVE : 0) | (point == null ? 0 : security(point.capabilities));
                i++;
            }
            int ip = active.isEmpty() ? 0 : connection.getIpAddress();
            int speed = active.isEmpty() ? 0 : Math.max(0, connection.getLinkSpeed()) * 1000;
            detail = size == 0 ? "No Wi-Fi networks visible yet." :
                    "Windows can see " + size + (size == 1 ? " network." : " networks.");
            host.publish(true, ip, speed, size == 0 ? detail : "Manage connections in Android Wi-Fi settings.",
                    names, signals, flags);
            host.networkChanged();
        } catch (SecurityException denied) {
            unavailable(true, "Check Android location permission and Wi-Fi access.");
        }
    }
}
