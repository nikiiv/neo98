// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.content.SharedPreferences;
import java.lang.reflect.Proxy;
import java.util.EnumSet;
import java.util.HashMap;
import static org.neo98.android.SystemOption.*;

public final class TestAndroidSystemOptions {
    public static void main(String[] args) {
        var values = new HashMap<String, Boolean>();
        var prefs = (SharedPreferences) Proxy.newProxyInstance(SharedPreferences.class.getClassLoader(),
                new Class<?>[]{SharedPreferences.class}, (proxy, method, params) -> {
                    if (!method.getName().equals("getBoolean")) throw new AssertionError(method);
                    return values.getOrDefault(params[0], (Boolean)params[1]);
                });
        var defaults = EnumSet.complementOf(EnumSet.of(SHORT, RESOLUTION));
        assert read(prefs, false).equals(defaults);
        assert read(prefs, true).contains(RESOLUTION);
        for (SystemOption option : values()) {
            var expected = defaults.clone();
            if (!expected.remove(option)) expected.add(option);
            if (option == BATCH) expected.removeAll(EnumSet.of(STRIPS, DISJOINT, SETS));
            if (option == DISJOINT) expected.remove(SETS);
            values.put(option.key, !defaults.contains(option));
            assert read(prefs, false).equals(expected) : option;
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
        System.out.println("SYSTEM OPTIONS PASS");
    }
}
