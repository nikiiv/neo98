// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import java.io.File;
import java.nio.file.Files;
import java.util.Arrays;
import java.util.Comparator;
import java.util.Locale;

final class StorageBrowser {
    static File[] list(File directory, String... extensions) {
        File[] items = directory.listFiles(file -> {
            if (file.isHidden() || Files.isSymbolicLink(file.toPath())) return false;
            if (file.isDirectory()) return true;
            String name = file.getName().toLowerCase(Locale.ROOT);
            for (String extension : extensions)
                if (name.endsWith(extension)) return file.isFile();
            return false;
        });
        if (items != null)
            Arrays.sort(items, Comparator.comparing((File f) -> !f.isDirectory())
                    .thenComparing(File::getName, String.CASE_INSENSITIVE_ORDER));
        return items;
    }
}
