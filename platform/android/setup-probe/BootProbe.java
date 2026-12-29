// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android.setupcheck;

import android.app.Activity;
import android.os.Bundle;
import android.system.Os;
import android.util.Log;
import android.widget.TextView;
import java.io.*;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.util.Arrays;
import java.util.concurrent.TimeUnit;
import java.security.SecureRandom;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;

/** Standalone APK. Boot only the bundled synthetic disk in app-private storage. */
public final class BootProbe extends Activity {
    private static final String TAG = "Neo98BootProbe";
    private TextView status;
    private Thread worker;

    @Override public void onCreate(Bundle saved) {
        super.onCreate(saved);
        status = new TextView(this);
        status.setTextSize(18);
        setContentView(status);
        worker = new Thread(() -> {
            try {
                runProbe();
            } catch (Exception failure) {
                Log.e(TAG, "Probe failed", failure);
                report("FAIL " + failure);
            }
        }, "boot-probe");
        worker.start();
    }

    @Override public void onDestroy() {
        worker.interrupt();
        super.onDestroy();
    }

    private void report(String message) {
        Log.i(TAG, message);
        runOnUiThread(() -> status.append(message + "\n"));
    }

    private void runProbe() throws Exception {
        Path root = getNoBackupFilesDir().toPath();
        String libraries = getApplicationInfo().nativeLibraryDir;
        for (String asset : getAssets().list("")) {
            if (asset.endsWith(".bin") || asset.equals("libs.txt")) {
                try (InputStream input = getAssets().open(asset)) {
                    Files.copy(input, root.resolve(asset), StandardCopyOption.REPLACE_EXISTING);
                }
            }
        }
        // APK extraction accepts lib*.so. Map versioned names to those signed libraries.
        for (String pair : Files.readAllLines(root.resolve("libs.txt"))) {
            String[] parts = pair.split(" ");
            Path link = root.resolve(parts[0]);
            Files.deleteIfExists(link);
            Os.symlink(libraries + "/" + parts[1], link.toString());
        }
        Path disk = root.resolve("disk.raw");
        Path floppy = root.resolve("floppy.img");
        Path cd = root.resolve("test.iso");
        // Different payload every time, including the last byte of the fourth IDE sector.
        byte[] block = new byte[2048];
        new SecureRandom().nextBytes(block);
        ByteBuffer.wrap(block).putInt(0x4e453938);
        try {
            bootImage(root, disk, 2L << 30);
            bootImage(root, floppy, 1440 * 1024);
            try (RandomAccessFile file = new RandomAccessFile(cd.toFile(), "rw")) {
                file.setLength(32 * 2048);
                file.seek(21 * 2048);
                file.write(block);
            }
            boot(root, libraries, true);
            boot(root, libraries, false);
            try (RandomAccessFile file = new RandomAccessFile(disk.toFile(), "r")) {
                file.seek(512);
                byte[] stored = new byte[block.length];
                file.readFully(stored);
                if (!Arrays.equals(stored, block)) throw new IOException("Sector mismatch");
            }
        } finally {
            Files.deleteIfExists(disk);
            Files.deleteIfExists(floppy);
            Files.deleteIfExists(cd);
        }
        report("PASS floppy, CD and IDE readback");
    }

    private static void bootImage(Path root, Path image, long length) throws IOException {
        Files.copy(root.resolve("boot.bin"), image, StandardCopyOption.REPLACE_EXISTING);
        try (RandomAccessFile file = new RandomAccessFile(image.toFile(), "rw")) {
            file.setLength(length);
        }
    }

    private void boot(Path root, String libraries, boolean first) throws Exception {
        String step = first ? "FLOPPY_CD_WRITE" : "IDE_CD_READ";
        Path serial = root.resolve("com1-" + step);
        Path log = root.resolve("qemu-" + step);
        Files.deleteIfExists(serial);
        ProcessBuilder vm = new ProcessBuilder(libraries + "/libvm.so", "-L", root.toString(),
                "-M", "pc", "-accel", "tcg", "-cpu", "pentium2", "-m", "128", "-smp", "1",
                "-vga", "cirrus", "-nic", "none", "-display", "none", "-no-reboot",
                "-serial", "file:" + serial, "-monitor", "none",
                "-drive", "file=disk.raw,format=raw,if=ide,index=0",
                "-drive", "file=test.iso,format=raw,media=cdrom,if=ide,index=2,readonly=on");
        if (first) {
            vm.command().addAll(Arrays.asList("-drive", "file=floppy.img,format=raw,if=floppy,index=0",
                    "-boot", "once=a,order=c"));
        } else {
            vm.command().addAll(Arrays.asList("-boot", "order=c"));
        }
        vm.directory(root.toFile());
        vm.environment().put("LD_LIBRARY_PATH", libraries + ":" + root);
        vm.environment().put("TMPDIR", root.toString());
        vm.redirectErrorStream(true).redirectOutput(log.toFile());
        report("Starting " + step);
        long start = android.os.SystemClock.elapsedRealtime();
        Process process = vm.start();
        try {
            if (!process.waitFor(45, TimeUnit.SECONDS)) throw new IOException("Boot timed out");
            if (process.exitValue() != 0 || !Files.isRegularFile(serial)
                    || !new String(Files.readAllBytes(serial), StandardCharsets.UTF_8).trim().equals("NEO98_PROBE_" + step))
                throw new IOException("Boot " + step + " failed, exit " + process.exitValue()
                        + " " + new String(Files.readAllBytes(log), StandardCharsets.UTF_8));
            report("COM1 " + step + " in " + (android.os.SystemClock.elapsedRealtime() - start) + " ms");
        } finally {
            if (process.isAlive()) process.destroyForcibly().waitFor();
        }
    }
}
