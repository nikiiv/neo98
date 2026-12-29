// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.app.*;
import android.content.*;
import android.os.*;
import java.io.*;
import java.util.Arrays;

/** The coordinator outlives the source picker. Only the main looper touches the UI and session. */
public final class InstallService extends Service {
    private static final String CHANNEL = "windows-setup";
    private static final int NOTICE = 98;
    private static Job active;

    interface Listener {
        void progress(String text, long copied);
        void finished(String error);
    }

    private static final class Job {
        final File source, home;
        final char[] key;
        Listener listener;
        Thread thread;
        String status = "Preparing Windows…", error;
        boolean finished;
        volatile boolean cancelled;
        long bytes;

        Job(File source, File home, char[] key) {
            this.source = source;
            this.home = home;
            this.key = key;
        }

        void deliver() {
            if (listener == null) return;
            if (finished) {
                active = null;
                listener.finished(error);
                listener = null;
            } else listener.progress(status, bytes);
        }
    }

    static void start(Context context, File source, File home, char[] key) throws IOException {
        if (active != null) {
            Arrays.fill(key, '\0');
            throw new IOException("Windows setup is already running.");
        }
        active = new Job(source, home, key);
        try {
            // Neither the key nor the image path belongs in an intent.
            context.startForegroundService(new Intent(context, InstallService.class));
        } catch (RuntimeException error) {
            Arrays.fill(key, '\0');
            active = null;
            throw new IOException("Open Neo98 in the foreground and try again.", error);
        }
    }

    static boolean pending() { return active != null; }

    static void attach(Listener listener) {
        if (active != null) {
            active.listener = listener;
            active.deliver();
        }
    }

    static void detach(Listener listener) {
        if (active != null && active.listener == listener) active.listener = null;
    }

    static void cancel() {
        Job job = active;
        if (job != null && !job.finished) {
            job.cancelled = true;
            if (job.thread != null) job.thread.interrupt();
        }
    }

    private final Handler ui = new Handler(Looper.getMainLooper());
    private NotificationManager notices;
    private PowerManager.WakeLock awake;

    @Override public IBinder onBind(Intent intent) { return null; }

    private Notification notice(String text) {
        Intent open = new Intent(this, SetupActivity.class).addFlags(
                Intent.FLAG_ACTIVITY_CLEAR_TOP | Intent.FLAG_ACTIVITY_SINGLE_TOP);
        PendingIntent show = PendingIntent.getActivity(this, 0, open, PendingIntent.FLAG_IMMUTABLE);
        return new Notification.Builder(this, CHANNEL).setSmallIcon(android.R.drawable.stat_sys_download)
                .setContentTitle("Installing Windows 98").setContentText(text)
                .setOnlyAlertOnce(true).setOngoing(true).setContentIntent(show).build();
    }

    @Override public int onStartCommand(Intent intent, int flags, int id) {
        Job job = active;
        if (job == null || job.finished) {
            stopSelf();
            return START_NOT_STICKY;
        }
        if (job.thread != null) return START_NOT_STICKY;
        notices = getSystemService(NotificationManager.class);
        try {
            notices.createNotificationChannel(new NotificationChannel(CHANNEL, "Windows installation",
                    NotificationManager.IMPORTANCE_LOW));
            startForeground(NOTICE, notice(job.status));
            awake = getSystemService(PowerManager.class).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK,
                    "Neo98:WindowsSetup");
            awake.acquire(125 * 60_000L);
            job.thread = new Thread(() -> perform(job), "windows-setup");
            job.thread.start();
        } catch (RuntimeException failure) {
            Arrays.fill(job.key, '\0');
            finish(job, "Could not start the installation service. Open Neo98 and retry.");
        }
        return START_NOT_STICKY;
    }

    private void update(Job job, String status, long bytes) {
        ui.post(() -> {
            if (active != job || job.finished || job.cancelled) return;
            if (status != null) {
                job.status = status;
                notices.notify(NOTICE, notice(status));
            }
            job.bytes = bytes;
            job.deliver();
        });
    }

    private void perform(Job job) {
        String error = null;
        try {
            if (job.cancelled) throw new InterruptedIOException();
            IsoInstaller.install(this, job.source, job.home, job.key,
                    message -> update(job, message, 0), (done, total) -> update(job, null, done));
        } catch (IOException | RuntimeException e) {
            error = e instanceof InterruptedIOException ? "Installation cancelled." :
                    e instanceof IOException && e.getMessage() != null ? e.getMessage() :
                    "Check storage permissions and free space, then try again.";
        } finally {
            Arrays.fill(job.key, '\0');
            String result = error;
            ui.post(() -> finish(job, result));
        }
    }

    private void finish(Job job, String error) {
        job.error = error;
        job.finished = true;
        if (awake != null && awake.isHeld()) awake.release();
        stopForeground(STOP_FOREGROUND_REMOVE);
        stopSelf();
        job.deliver();
    }

    @Override public void onTimeout(int startId, int type) {
        cancel();
        stopSelf(startId);
    }

    @Override public void onDestroy() {
        if (active != null && !active.finished) cancel();
        if (awake != null && awake.isHeld()) awake.release();
        super.onDestroy();
    }
}
