// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;

// Run with javac and java on the host. No Windows binaries or Android SDK.
public final class MacMachineTest {
    private static File folder;

    private static void entry(ZipOutputStream zip, String name, byte[] contents) throws IOException {
        zip.putNextEntry(new ZipEntry(name));
        zip.write(contents);
        zip.closeEntry();
    }

    private static File zip(String prefix, String other, String skip) throws IOException {
        File file = File.createTempFile("example-", ".zip", folder);
        try (ZipOutputStream zip = new ZipOutputStream(new FileOutputStream(file))) {
            entry(zip, "__MACOSX/._C.registry", new byte[1]);
            for (String item : Arrays.asList("C.registry", "C/.neo98-index", "C/WINDOWS/USER.DAT",
                    "C/WINDOWS/EXPLORER.EXE", "C/WINDOWS/SYSTEM.DAT", "C/My Documents/Empty/",
                    "C/My Documents/Long name.txt", "C/WINDOWS/._EXPLORER.EXE", "C.host-lock")) {
                if (item.equals(skip)) continue;
                byte[] contents = item.equals("C.registry") ? "NEO98REG1".getBytes("US-ASCII") : new byte[8];
                entry(zip, prefix + item, item.endsWith("/") ? new byte[0] : contents);
            }
            if (other != null) entry(zip, other, new byte[5]);
        }
        return file;
    }

    private static void check(boolean condition) {
        if (!condition) throw new AssertionError();
    }

    private static void reject(File source, File home) throws IOException {
        try {
            MacMachine.install(source, home, (done, total) -> {});
            throw new AssertionError("Imported invalid machine");
        } catch (IOException expected) {
            check(!home.exists());
            check(folder.listFiles(f -> f.getName().startsWith(".neo98-import-")).length == 0);
        }
    }

    public static void main(String[] args) throws Exception {
        folder = new File(args[0]);
        File home = new File(folder, "Installation");
        for (String missing : Arrays.asList("C.registry", "C/.neo98-index", "C/WINDOWS/SYSTEM.DAT",
                "C/WINDOWS/USER.DAT", "C/WINDOWS/EXPLORER.EXE")) reject(zip("", null, missing), home);
        for (String entry : Arrays.asList("C/../../outside", "/absolute", "C/..\\outside", "C/./dot",
                "C//double", "C/bad:drive", "C/windows/user.dat", "Other/C.registry"))
            reject(zip("", entry, ""), home);
        check(!new File(folder, "outside").exists());

        File fromMac = new File(folder, "WithD");
        MacMachine.install(zip("Folder/", "Folder/D/Saves/Game.dat", ""), fromMac, (done, total) -> {});
        check(new File(fromMac, "D/Saves/Game.dat").length() == 5);
        File old = new File(folder, "Old");
        check(old.mkdir());
        MacMachine.internalDrive(old);
        check(new File(old, "D").isDirectory());
        File isolated = new File(folder, "Neo98-ISO-Test");
        check(isolated.mkdir());
        try {
            MacMachine.install(zip("", null, ""), isolated, (done, total) -> {});
            throw new AssertionError("Replaced isolated destination");
        } catch (IOException expected) {
            check(expected.getMessage().contains(isolated.getName()));
        }
        File archive = zip("My Mac/", null, "");
        // A converted FAT image and the ZIP route share publication. Corruption
        // between a successful import and the following cold start must be detected.
        File staged = new File(folder, "Converted");
        File converted = new File(folder, "Published");
        MacMachine.install(archive, staged, (done, total) -> {});
        try {
            MacMachine.publishTree(staged, converted, (done, total) -> {
                throw new IllegalStateException("cancel copy");
            });
            throw new AssertionError("Cancelled tree published");
        } catch (IllegalStateException expected) {
            check(!converted.exists());
            MacMachine.validate(staged);
        }
        MacMachine.publishTree(staged, converted, (done, total) -> {});
        MacMachine.validate(converted);
        check(new File(converted, "C/My Documents/Empty").isDirectory());
        check(new File(converted, "D").isDirectory());
        check(new File(converted, "C/.neo98-index").isFile());
        check(Arrays.equals(Files.readAllBytes(new File(staged, "C.registry").toPath()),
                Files.readAllBytes(new File(converted, "C.registry").toPath())));
        try {
            MacMachine.publishTree(staged, converted, (done, total) -> {});
            throw new AssertionError("Replaced an existing installation");
        } catch (IOException expected) { MacMachine.validate(converted); }
        for (String required : List.of("C.registry", "C/.neo98-index", "C/WINDOWS/EXPLORER.EXE",
                "C/WINDOWS/SYSTEM.DAT", "C/WINDOWS/USER.DAT")) {
            Path item = new File(converted, required).toPath();
            byte[] original = Files.readAllBytes(item);
            if (required.equals("C.registry")) Files.write(item, new byte[9]);
            else Files.delete(item);
            try {
                MacMachine.validate(converted);
                throw new AssertionError("Accepted damaged " + required);
            } catch (IOException expected) {
                Files.write(item, original);
                MacMachine.validate(converted);
            }
        }
        try {
            MacMachine.install(archive, home, (done, total) -> {
                if (done > 0) throw new IllegalStateException("simulated interruption");
            });
            throw new AssertionError("Missed interruption");
        } catch (IllegalStateException expected) {
            check(!home.exists());
        }
        for (String prefix : Arrays.asList("", "Mac folder/", "parent/Mac folder/")) {
            File dest = Files.createTempDirectory(folder.toPath(), "case-").resolve("Neo98").toFile();
            MacMachine.install(zip(prefix, null, ""), dest, (done, total) -> check(done <= total));
            check(MacMachine.installed(dest));
            check(new File(dest, "D").isDirectory());
            File keep = new File(dest, "D/Installed.txt");
            check(keep.createNewFile());
            MacMachine.internalDrive(dest);
            check(keep.exists());
            check(new File(dest, "C/My Documents/Empty").isDirectory());
            check(new File(dest, "C/My Documents/Long name.txt").length() == 8);
            check(new File(dest, "C/.neo98-index").isFile());
            check(!new File(dest, "C.host-lock").exists());
            check(!new File(dest, "C/WINDOWS/._EXPLORER.EXE").exists());
            File sentinel = new File(dest, "Do not replace");
            check(sentinel.createNewFile());
            try {
                MacMachine.install(archive, dest, (done, total) -> {});
                throw new AssertionError("Overwrote already-installed machine");
            } catch (IOException expected) { check(sentinel.exists()); }
        }
        check(folder.listFiles(f -> f.getName().startsWith(".neo98-import-")).length == 0);
        System.out.println("Mac ZIP validation, extraction, rollback and overwrite checks passed.");
    }
}
