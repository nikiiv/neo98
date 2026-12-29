// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.view.Gravity;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.io.File;
import java.io.IOException;
import java.util.concurrent.Executor;

/** Reflow the existing controls and guest display without touching the VM. */
final class SetupScreen extends LinearLayout {
    private final ImageView guest;
    private final TextView placeholder;
    private final File png, request;
    private final Executor worker;
    private Runnable poll;

    SetupScreen(Context context, View controls, Executor worker) {
        super(context);
        this.worker = worker;
        png = new File(context.getNoBackupFilesDir(), "setup/guest.png");
        request = new File(context.getNoBackupFilesDir(), "guest.request");
        setGravity(Gravity.CENTER);
        addView(controls);
        FrameLayout display = new FrameLayout(context);
        display.setBackgroundColor(0xff101619);
        addView(display);
        placeholder = new TextView(context);
        placeholder.setTextColor(0xffefefea);
        placeholder.setTextSize(15);
        placeholder.setGravity(Gravity.CENTER);
        placeholder.setText("Windows Setup preview paused");
        display.addView(placeholder);
        guest = new ImageView(context);
        guest.setContentDescription("Windows 98 Setup display");
        guest.setScaleType(ImageView.ScaleType.FIT_CENTER);
        display.addView(guest);
    }

    @Override protected void onMeasure(int widthSpec, int heightSpec) {
        int width = MeasureSpec.getSize(widthSpec), height = MeasureSpec.getSize(heightSpec);
        int gap = Math.round(12 * getResources().getDisplayMetrics().density);
        boolean wide = width > height;
        setOrientation(wide ? HORIZONTAL : VERTICAL);
        View controls = getChildAt(0);
        LayoutParams info = (LayoutParams)controls.getLayoutParams();
        LayoutParams picture = (LayoutParams)getChildAt(1).getLayoutParams();
        info.width = wide ? Math.min(width * 2 / 5, gap * 36) : width;
        int limit = wide ? height : height / 2;
        controls.measure(MeasureSpec.makeMeasureSpec(info.width, MeasureSpec.EXACTLY),
                MeasureSpec.makeMeasureSpec(limit, MeasureSpec.AT_MOST));
        info.height = controls.getMeasuredHeight();
        picture.setMargins(wide ? gap : 0, wide ? 0 : gap, 0, 0);
        int room = wide ? width - info.width - gap : width;
        picture.height = Math.max(0, Math.min(wide ? height : height - info.height - gap, room * 3 / 4));
        picture.width = picture.height * 4 / 3;
        super.onMeasure(widthSpec, heightSpec);
    }

    void watch() {
        if (poll != null) return;
        poll = new Runnable() {
            @Override public void run() { workerFrame(this); }
        };
        post(poll);
    }

    void pause() {
        if (poll == null) return;
        removeCallbacks(poll);
        poll = null;
        worker.execute(request::delete);
        guest.setImageDrawable(null);
        placeholder.setVisibility(VISIBLE);
    }

    private void workerFrame(Runnable session) {
        if (poll != session) return;
        worker.execute(() -> {
            Bitmap frame = null;
            if (png.isFile()) {
                frame = BitmapFactory.decodeFile(png.getPath());
                png.delete();
            }
            try {
                request.createNewFile();
            } catch (IOException ignored) {
                // A missing frame is harmless during boot or a reboot.
            }
            Bitmap result = frame;
            post(() -> {
                if (poll != session) return;
                placeholder.setVisibility(result == null ? VISIBLE : GONE);
                guest.setImageBitmap(result);
                postDelayed(session, 2000);
            });
        });
    }
}
