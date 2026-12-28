// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.os.storage.StorageManager;
import android.os.storage.StorageVolume;
import android.widget.CheckBox;

import java.io.File;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

// Browse only volumes exposed by Android to this app. Enumeration of a
// removable volume can block, even when it still appears in StorageManager.
final class MediaPicker {
    private static final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final MachinePanel panel;
    private final boolean drive;
    private boolean protect;

    MediaPicker(MachinePanel panel, boolean drive) {
        this.panel = panel;
        this.drive = drive;
    }

    void roots() {
        panel.folder(drive ? "Choose a folder for D:" : "Choose a CD-ROM for E:");
        StorageManager storage = panel.host.getSystemService(StorageManager.class);
        for (StorageVolume volume : storage.getStorageVolumes()) {
            File root = volume.getDirectory();
            if (root != null) {
                String name = volume.isPrimary() ? "Internal storage" : volume.getDescription(panel.host);
                panel.button(name, () -> open(root, root));
            }
        }
        panel.button("Cancel", panel::cancelPicker);
    }

    private void open(File root, File dir) {
        panel.folder(dir.toString());
        panel.button("↑  Up", () -> {
            if (root.equals(dir)) roots();
            else open(root, dir.getParentFile());
        });
        if (drive) {
            CheckBox readOnly = panel.check("Read-only", protect);
            readOnly.setOnCheckedChangeListener((v, checked) -> protect = checked);
        }
        if (!root.equals(dir))
            panel.button(drive ? "Use this folder as D:" : "Use this folder as CD-ROM",
                    () -> panel.request(drive ? "drive" : "disc", dir.getPath(), !drive || protect));
        android.widget.LinearLayout container = panel.content();
        worker.execute(() -> {
            File[] files = StorageBrowser.list(dir, drive ? new String[0] : new String[]{".iso", ".cue"});
            panel.host.runOnUiThread(() -> {
                if (!panel.isShowing() || container != panel.content()) return;
                if (files == null) panel.note("Cannot read this location.");
                else for (File file : files) {
                    if (file.isDirectory()) panel.button("▸  " + file.getName(), () -> open(root, file));
                    else panel.button(file.getName(), () -> panel.request("disc", file.getPath(), true));
                }
            });
        });
    }
}
