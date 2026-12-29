// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.content.Context;
import android.system.ErrnoException;
import android.system.Os;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.Arrays;
import java.util.concurrent.TimeUnit;
import java.util.function.Consumer;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/** Private VM and answer files. Only a finished machine crosses into Documents. */
final class IsoInstaller {
    private static void interrupted() throws InterruptedIOException {
        if (Thread.currentThread().isInterrupted()) throw new InterruptedIOException("Installation cancelled.");
    }

    private static void unpack(Context context, File root, File libraries) throws IOException {
        try (ZipInputStream zip = new ZipInputStream(context.getAssets().open("installer.zip"))) {
            ZipEntry entry;
            while ((entry = zip.getNextEntry()) != null) {
                interrupted();
                Path dest = root.toPath().resolve(entry.getName()).normalize();
                if (!dest.startsWith(root.toPath())) throw new IOException("Invalid setup asset.");
                Files.createDirectories(dest.getParent());
                Files.copy(zip, dest);
            }
        }
        for (String line : Files.readAllLines(new File(root, "links.txt").toPath())) {
            String[] parts = line.split(" ");
            if (parts.length != 2) throw new IOException("Missing setup tool alias.");
            File link = new File(root, parts[0]);
            if (!link.toPath().normalize().startsWith(root.toPath()) || !parts[1].matches("lib[.a-zA-Z0-9_+-]+\\.so"))
                throw new IOException("Invalid setup tool alias.");
            Files.createDirectories(link.getParentFile().toPath());
            try {
                Os.symlink(new File(libraries, parts[1]).getPath(), link.getPath());
            } catch (ErrnoException error) {
                throw new IOException("Could not link the installation tools.", error);
            }
        }
    }

    private static void stageImage(File source, File root) throws IOException {
        long size = source.length();
        if (!source.isFile() || Files.isSymbolicLink(source.toPath()) || size < 32768 || size > (2L << 30))
            throw new IOException("Select a full Windows 98 SE ISO.");
        if (root.getUsableSpace() < size + (3L << 30))
            throw new IOException("Free at least 3 GiB plus the size of the CD image.");
        try (InputStream input = Files.newInputStream(source.toPath(), LinkOption.NOFOLLOW_LINKS);
             OutputStream out = Files.newOutputStream(root.toPath().resolve("source.iso"), StandardOpenOption.CREATE_NEW)) {
            byte[] buf = new byte[256 * 1024];
            long count = 0;
            int n;
            while ((n = input.read(buf)) != -1) {
                interrupted();
                count += n;
                if (count > size) throw new IOException("ISO changed during copy.");
                out.write(buf, 0, n);
            }
            if (count != size) throw new IOException("Incomplete CD image.");
        }
    }

    private static void run(File root, File libraries, char[] key, Consumer<String> progress)
            throws IOException {
        ProcessBuilder job = new ProcessBuilder(new File(libraries, "libsetupworker.so").getPath());
        job.directory(root).redirectErrorStream(true);
        job.environment().put("LD_LIBRARY_PATH", libraries + ":" + root);
        job.environment().put("TMPDIR", root.getPath());
        job.environment().put("NEO98_WIN98_ROOT", new File(root, "machine/C").getPath());
        Process process = job.start();
        try {
            try (OutputStream stdin = process.getOutputStream()) {
                for (char c : key) stdin.write(c);
                stdin.write('\n');
            }
            String failure = "Windows installation stopped. Check the ISO and try again.";
            String phase = "Windows Setup";
            try (BufferedReader out = new BufferedReader(new InputStreamReader(
                    process.getInputStream(), StandardCharsets.UTF_8))) {
                while (true) {
                    interrupted();
                    if (!out.ready() && process.isAlive()) {
                        Thread.sleep(250);
                        continue;
                    }
                    String line = out.readLine();
                    if (line == null) break;
                    // Only display the assistant's status protocol. Do not send guest
                    // output, the answer file or Python tracebacks to logcat.
                    if (line.matches("(?i).*[a-z0-9]{5}(-[a-z0-9]{5}){4}.*")) continue;
                    if (line.startsWith("setup: ERROR: ")) {
                        failure = line.substring(14).replace(root.getAbsolutePath(), "installation");
                    } else if (line.startsWith("setup: ") && !line.contains(" min elapsed,")) {
                        phase = line.startsWith("setup: copying") ? "Converting the Windows drive…"
                                : line.substring(7);
                        progress.accept(phase);
                    } else if (line.startsWith("setup: ")) {
                        progress.accept(phase + "\n" + line.substring(7));
                    }
                }
            }
            int result = process.waitFor();
            if (result == 3) throw new IOException("Check your Windows 98 product key and try again.");
            if (result != 0) throw new IOException(failure + " (" + result + ")");
        } catch (InterruptedException stopped) {
            throw new InterruptedIOException("Installation cancelled.");
        } finally {
            if (process.isAlive()) {
                process.destroy();
                try {
                    if (!process.waitFor(10, TimeUnit.SECONDS)) process.destroyForcibly().waitFor();
                } catch (InterruptedException interrupted) {
                    process.destroyForcibly();
                    Thread.currentThread().interrupt();
                }
            }
        }
    }

    static void install(Context context, File source, File home, char[] key, Consumer<String> status,
                        MacMachine.Progress progress) throws IOException {
        File root = new File(context.getNoBackupFilesDir(), "setup");
        try {
            if (home.exists()) throw new IOException("Move the previous installation aside first.");
            MacMachine.cleanup(root);
            Files.createDirectory(root.toPath());
            status.accept("Copying the installation CD…");
            stageImage(source, root);
            status.accept("Preparing the installer…");
            File libraries = new File(context.getApplicationInfo().nativeLibraryDir);
            unpack(context, root, libraries);
            run(root, libraries, key, status);
            File machine = new File(root, "machine");
            interrupted();
            status.accept("Saving Windows…");
            MacMachine.publishTree(machine, home, progress);
        } finally {
            Arrays.fill(key, '\0');
            MacMachine.cleanup(root);
        }
    }
}
