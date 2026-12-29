// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.content.SharedPreferences;
import java.util.EnumSet;

// Boot settings live outside the guest and its save states. The stable
// preference names also form the native configuration tokens.
enum SystemOption {
    RESOLUTION("desktop1280", "Use 1280 × 1024"),
    CACHE("pipelineCache", "Persistent Vulkan pipeline cache"),
    BATCH("batch", "Batch compatible draws"),
    STRIPS("strips", "Join triangle strips", BATCH),
    DISJOINT("disjoint", "Group non-overlapping triangle fans", BATCH),
    SETS("fanSets", "Keep fan groups across texture changes", DISJOINT),
    BINDINGS("bindings", "Skip redundant Vulkan bindings"),
    DESCRIPTORS("descriptors", "Reuse descriptor lookup storage"),
    VERTICES("compactVertices", "Copy only referenced vertices"),
    CLEAR("clearUpload", "Skip surface uploads before full clears"),
    COLOR("fastColor", "Accelerate 16-bit color conversion"),
    COPY("combinedCopy", "Retain full color during conversion"),
    SCALE("fastScale", "Accelerate game scaling"),
    POLLS("alignPolls", "Align display updates with DirectDraw"),
    EXITS("sharedExits", "Share FEX block exits"),
    SHORT("shortBlocks", "Use shorter FEX blocks"),
    IDLE("idleDeadlines", "Limit idle sleep to guest deadlines");

    final String key, label;
    final SystemOption parent;

    SystemOption(String key, String label) { this(key, label, null); }
    SystemOption(String key, String label, SystemOption parent) {
        this.key = key;
        this.label = label;
        this.parent = parent;
    }

    static EnumSet<SystemOption> read(SharedPreferences prefs, boolean high) {
        EnumSet<SystemOption> result = EnumSet.noneOf(SystemOption.class);
        for (SystemOption option : values()) {
            if (option.parent != null && !result.contains(option.parent)) continue;
            boolean fallback = option == RESOLUTION ? high : option != SHORT;
            if (prefs.getBoolean(option.key, fallback)) result.add(option);
        }
        return result;
    }
}
