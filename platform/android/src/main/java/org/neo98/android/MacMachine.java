// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import java.io.*;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.util.*;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

// Import one Mac installation with its optional second drive. The native volume uses the hidden
// directory indexes and the registry uses a journal next to the drive.
final class MacMachine {
    interface Progress {
        void update(long done, long total);
    }

    private static final int MAX_ENTRIES = 200000;
    private static final long RESERVE = 128L << 20;
    private static final String INVALID = "Choose a Mac installation ZIP containing C and C.registry together.";

    static boolean installed(File home) {
        return new File(home, "C").isDirectory() && new File(home, "C.registry").isFile();
    }

    static void internalDrive(File home) throws IOException {
        File drive = new File(home, "D");
        if (!drive.isDirectory() && !drive.mkdir() && !drive.isDirectory())
            throw new IOException("Cannot open Internal D. Check the machine's D folder and storage access.");
    }

    static void validate(File home) throws IOException {
        if (!installed(home)) throw new IOException(INVALID);
        if (new File(home, "C.registry").length() < 9)
            throw new IOException("Incomplete registry. Include C.registry from the same closed installation.");
        try (DataInputStream stream = new DataInputStream(new FileInputStream(new File(home, "C.registry")))) {
            long signature = stream.readLong();
            // The same signatures accepted by registry_persist.cpp.
            if ((signature != 0x4e454f3938524547L && signature != 0x41524d3938524547L) ||
                    stream.read() != '1') throw new IOException("Unrecognized C.registry journal.");
        }
        // Accept the older index naming supported by tools/legacy_data.h.
        String legacy = "." + new String(new char[]{97, 114, 109, 57, 56}) + "-index";
        File drive = new File(home, "C");
        if (!new File(drive, ".neo98-index").isFile() && !new File(drive, legacy).isFile())
            throw new IOException("Missing drive index. Compress the entire Mac folder, including its hidden files.");
        for (String required : new String[]{"EXPLORER.EXE", "SYSTEM.DAT", "USER.DAT"}) {
            File file = new File(home, "C/WINDOWS/" + required);
            if (!file.isFile() || file.length() == 0)
                throw new IOException("Missing Windows file: " + required);
        }
    }

    private static boolean metadata(String path) {
        for (String part : path.split("/")) {
            if (part.equals("__MACOSX") || part.equals(".DS_Store") || part.startsWith("._")) return true;
        }
        return false;
    }

    private static void safeName(String name) throws IOException {
        if (name.isEmpty() || name.startsWith("/") || name.length() > 4096 || name.indexOf('\\') >= 0 ||
                name.indexOf('\0') >= 0 || name.endsWith("//"))
            throw new IOException("Invalid ZIP path.");
        for (String part : name.split("/")) {
            if (part.isEmpty() || part.equals(".") || part.equals("..") || part.endsWith(".") ||
                    part.endsWith(" ") || part.indexOf(':') >= 0)
                throw new IOException("The ZIP contains an unsafe or unsupported filename.");
        }
    }

    private static String archiveRoot(ZipFile zip) throws IOException {
        String prefix = null;
        if (zip.size() > MAX_ENTRIES) throw new IOException("Too many files in the ZIP.");
        for (Enumeration<? extends ZipEntry> it = zip.entries(); it.hasMoreElements();) {
            ZipEntry entry = it.nextElement();
            String name = entry.getName();
            safeName(name);
            if (metadata(name) || entry.isDirectory()) continue;
            if (name.equals("C.registry") || name.endsWith("/C.registry")) {
                if (prefix != null) throw new IOException("Select a ZIP with only one installation.");
                prefix = name.substring(0, name.length() - "C.registry".length());
            }
        }
        if (prefix == null) throw new IOException(INVALID);
        return prefix;
    }

    private static long remaining(File dest) {
        return Math.max(0, dest.getUsableSpace() - RESERVE);
    }

    private static void requireSpace(File dest, long bytes) throws IOException {
        if (bytes > remaining(dest))
            throw new IOException("Free more internal storage and try again. Allow room for the expanded drive and saves.");
    }

    private static void directory(File folder) throws IOException {
        if (!folder.isDirectory() && !folder.mkdirs() && !folder.isDirectory())
            throw new IOException("Cannot create the installation folder. Check storage access and available space.");
    }

    private static final class Writer {
        final File stage;
        final Progress progress;
        final byte[] buffer = new byte[128 * 1024];
        long written, nextReport, total;

        Writer(File stage, Progress progress) {
            this.stage = stage;
            this.progress = progress;
        }

        void copy(String name, InputStream input, long size, long checksum, long modified) throws IOException {
            if (Thread.currentThread().isInterrupted()) throw new InterruptedIOException();
            File target = new File(stage, name);
            directory(target.getParentFile());
            if (!target.createNewFile()) throw new IOException("Two entries use the same Android filename.");
            CRC32 crc = new CRC32();
            long count = 0;
            try (OutputStream out = new BufferedOutputStream(new FileOutputStream(target))) {
                int n;
                while ((n = input.read(buffer)) != -1) {
                    if (Thread.currentThread().isInterrupted()) throw new InterruptedIOException();
                    count += n;
                    if (count > size) throw new IOException("A ZIP entry exceeds its reported size.");
                    out.write(buffer, 0, n);
                    crc.update(buffer, 0, n);
                    written += n;
                    if (written >= nextReport) {
                        nextReport = written + (8 << 20);
                        progress.update(written, total);
                    }
                }
            }
            if (count != size || (checksum >= 0 && crc.getValue() != checksum))
                throw new IOException("Incomplete or corrupt installation. Create a new ZIP and retry.");
            if (modified > 0) target.setLastModified(modified);
        }

        // ISO conversion runs in private storage. Stage with the same space,
        // collision and cancellation checks used for ZIP entries.
        void tree(File root, File directory) throws IOException {
            File[] files = directory.listFiles();
            if (files == null) throw new IOException("Cannot read the converted installation.");
            for (File file : files) {
                if (Thread.currentThread().isInterrupted()) throw new InterruptedIOException();
                if (Files.isSymbolicLink(file.toPath())) throw new IOException("Unexpected link in Windows files.");
                String name = root.toPath().relativize(file.toPath()).toString();
                if (directory.equals(root) && !name.equals("C") && !name.equals("C.registry")) continue;
                safeName(name);
                if (file.isDirectory()) {
                    directory(new File(stage, name));
                    tree(root, file);
                } else {
                    if (!file.isFile()) throw new IOException("Invalid Windows file.");
                    requireSpace(stage, file.length());
                    try (InputStream input = new FileInputStream(file)) {
                        copy(name, input, file.length(), -1, file.lastModified());
                    }
                }
            }
        }

        void extract(File source) throws IOException {
            try (ZipFile zip = new ZipFile(source)) {
                String root = archiveRoot(zip);
                Map<String, ZipEntry> entries = new LinkedHashMap<>();
                Set<String> names = new HashSet<>();
                long available = remaining(stage);
                for (Enumeration<? extends ZipEntry> it = zip.entries(); it.hasMoreElements();) {
                    ZipEntry entry = it.nextElement();
                    String name = entry.getName();
                    if (!name.startsWith(root) || metadata(name)) continue;
                    String path = name.substring(root.length());
                    if (!path.equals("C.registry") && !path.startsWith("C/") && !path.startsWith("D/")) continue;
                    String key = entry.isDirectory() ? path.substring(0, path.length() - 1) : path;
                    if (!names.add(key.toLowerCase(Locale.ROOT)))
                        throw new IOException("The ZIP contains duplicate filenames.");
                    if (entry.getSize() < 0 || entry.getSize() > available - total)
                        throw new IOException("Insufficient space for the expanded installation and saves.");
                    total += entry.getSize();
                    entries.put(path, entry);
                }
                progress.update(0, total);
                for (Map.Entry<String, ZipEntry> item : entries.entrySet()) {
                    ZipEntry entry = item.getValue();
                    if (entry.isDirectory()) {
                        directory(new File(stage, item.getKey()));
                    } else {
                        if (entry.getCrc() < 0) throw new IOException("Missing ZIP checksum.");
                        try (InputStream input = zip.getInputStream(entry)) {
                            copy(item.getKey(), input, entry.getSize(), entry.getCrc(), entry.getTime());
                        }
                    }
                }
            }
        }
    }

    static void cleanup(File dir) throws IOException {
        if (Files.isDirectory(dir.toPath(), LinkOption.NOFOLLOW_LINKS)) {
            File[] files = dir.listFiles();
            if (files == null) throw new IOException("Cannot read the temporary import folder.");
            for (File file : files) cleanup(file);
        }
        Files.deleteIfExists(dir.toPath());
    }

    static void install(File source, File home, Progress progress) throws IOException {
        publish(home, stage -> new Writer(stage, progress).extract(source));
    }

    private interface Source {
        void stage(File dest) throws IOException;
    }

    static void publishTree(File source, File home, Progress progress) throws IOException {
        validate(source);
        publish(home, stage -> {
            Writer writer = new Writer(stage, progress);
            writer.tree(source, source);
        });
    }

    private static void publish(File home, Source source) throws IOException {
        if (home.exists()) throw new IOException(home.getName() + " already exists. Move it aside before importing.");
        File parent = home.getParentFile();
        directory(parent);
        requireSpace(parent, 1);
        File stage = Files.createTempDirectory(parent.toPath(), ".neo98-import-").toFile();
        try {
            source.stage(stage);
            if (Thread.currentThread().isInterrupted()) throw new InterruptedIOException();
            validate(stage);
            internalDrive(stage);
            if (home.exists()) throw new IOException("The destination appeared during import. Check Documents.");
            Files.move(stage.toPath(), home.toPath());
        } catch (IOException | RuntimeException e) {
            try { cleanup(stage); }
            catch (IOException failure) { e.addSuppressed(failure); }
            throw e;
        }
    }
}
