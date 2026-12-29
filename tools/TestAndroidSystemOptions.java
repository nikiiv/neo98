// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import java.util.EnumSet;
import java.util.HashMap;
import static org.neo98.android.SystemOption.*;

public final class TestAndroidSystemOptions {
    public static void main(String[] args) {
        var values = new HashMap<String, Boolean>();
        Preferences prefs = values::getOrDefault;
        var defaults = EnumSet.complementOf(EnumSet.of(SHORT, RESOLUTION));
        assert read(prefs, false).equals(defaults);
        assert read(prefs, true).contains(RESOLUTION);
        // Pass production preference tokens to the host-side native decoder.
        System.out.println("default " + encode(read(prefs, false), false));
        System.out.println("fps " + encode(read(prefs, false), true));
        for (SystemOption option : values()) {
            var expected = defaults.clone();
            if (!expected.remove(option)) expected.add(option);
            if (option == BATCH) expected.removeAll(EnumSet.of(STRIPS, DISJOINT, SETS));
            if (option == DISJOINT) expected.remove(SETS);
            values.put(option.key, !defaults.contains(option));
            assert read(prefs, false).equals(expected) : option;
            System.out.println(option.key + " " + encode(read(prefs, false), false));
            values.clear();
        }
        // Old Video preferences and a hidden child's choice survive a parent toggle.
        values.put("pipelineCache", false);
        values.put("desktop1280", false);
        values.put(STRIPS.key, false);
        values.put(BATCH.key, false);
        assert !read(prefs, true).contains(SETS);
        values.put(BATCH.key, true);
        assert read(prefs, true).contains(SETS);
        defaults.removeAll(EnumSet.of(CACHE, STRIPS));
        assert read(prefs, true).equals(defaults);
        System.err.println("SYSTEM OPTIONS PASS");
    }
}
