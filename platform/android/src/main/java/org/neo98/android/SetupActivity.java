// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.app.Activity;
import android.app.NativeActivity;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.text.TextUtils;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.Comparator;
import java.util.Locale;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class SetupActivity extends Activity {
    private static final int ACCESS = 1, CHOOSE = 2, REVIEW = 3, IMPORT = 4;
    private static final int INK = 0xff132c43, BLUE = 0xff00377d;
    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private File root, home, current, selection;
    private LinearLayout panel;
    private int page;
    private boolean waiting, importing;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT, this::back);
        root = Environment.getExternalStorageDirectory();
        home = new File(root, Environment.DIRECTORY_DOCUMENTS + "/Neo98");
        current = new File(root, Environment.DIRECTORY_DOWNLOADS);
        if (state != null) {
            current = new File(state.getString("folder", current.getPath()));
            waiting = state.getBoolean("waiting");
        }
    }

    @Override protected void onSaveInstanceState(Bundle state) {
        super.onSaveInstanceState(state);
        state.putString("folder", current.getPath());
        state.putBoolean("waiting", waiting);
    }

    @Override protected void onResume() {
        super.onResume();
        if (importing) return;
        if (!Environment.isExternalStorageManager()) {
            permission(waiting ? "Return to Settings and allow Neo98 to manage files to continue." : null);
        } else if (page == ACCESS || page == 0) {
            if (home.exists()) {
                File location = new File(getFilesDir(), "machine.path");
                if (MacMachine.installed(home) && location.isFile() && new File(getFilesDir(), "launch").isFile())
                    startWindows();
                else existing();
            } else if (new File(getFilesDir(), "machine.path").exists()) {
                existing();
            } else {
                browse(current);
            }
        }
        waiting = false;
    }

    @Override protected void onDestroy() {
        worker.shutdownNow();
        super.onDestroy();
    }

    private void startWindows() {
        try {
            MacMachine.internalDrive(home);
            startActivity(new Intent(this, NativeActivity.class));
            finish();
        } catch (IOException e) {
            importing = false;
            getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            existing();
            warning(e.getMessage());
        }
    }

    private void permission(String message) {
        begin(ACCESS, "Windows setup");
        heading("Give Windows a home");
        paragraph("Allow All files access so Neo98 can browse for your Mac ZIP and read and write the Windows drive in shared storage.");
        location();
        paragraph("You can open this folder in your file manager. Only run installations you trust. This permission allows access to other files in shared storage.");
        if (message != null) warning(message);
        action("Open storage settings", v -> {
            waiting = true;
            try {
                startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                        Uri.parse("package:" + getPackageName())));
            } catch (ActivityNotFoundException e) {
                try {
                    startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
                } catch (ActivityNotFoundException unavailable) {
                    warning("Open Android Settings, then Special app access and All files access. Enable Neo98.");
                }
            }
        });
    }

    private void existing() {
        begin(REVIEW, "Windows setup");
        location();
        if (MacMachine.installed(home)) {
            heading("Use this installation?");
            paragraph("This folder already contains a drive and registry. Open it only if you recognize its contents.");
            action("Use this installation", v -> install(null));
        } else {
            heading("Check your installation");
            paragraph("Restore C and C.registry together here. To start over, move the old folder somewhere safe first.");
            action("Check again", v -> {
                if (home.exists()) existing();
                else browse(current);
            });
        }
        secondary("Close", v -> finish());
    }

    private void browse(File folder) {
        if (!Environment.isExternalStorageManager()) {
            permission(null);
            return;
        }
        if (!folder.isDirectory() || (!folder.equals(root) && !folder.toPath().startsWith(root.toPath())))
            folder = root;
        current = folder;
        begin(CHOOSE, "Select a ZIP");
        TextView title = label(current.equals(root) ? "Internal storage" :
                "Internal storage / " + current.getPath().substring(root.getPath().length() + 1), 18, true);
        title.setSingleLine();
        title.setEllipsize(TextUtils.TruncateAt.START);
        LinearLayout row = row();
        if (!current.equals(root)) option(row, "Up", v -> browse(current.getParentFile()));
        option(row, "Downloads", v -> browse(new File(root, Environment.DIRECTORY_DOWNLOADS)));
        option(row, "Internal storage", v -> browse(root));
        paragraph("Close Neo98 on your Mac and compress its folder in Finder. Copy the ZIP to this device.");
        File dir = current;
        ListView list = new ListView(this);
        list.setBackgroundColor(Color.WHITE);
        panel.addView(list, new LinearLayout.LayoutParams(-1, 0, 1));
        worker.execute(() -> {
            File[] items = dir.listFiles(f -> !f.isHidden() && !java.nio.file.Files.isSymbolicLink(f.toPath()) &&
                    (f.isDirectory() || (f.isFile() && f.getName().toLowerCase(Locale.ROOT).endsWith(".zip"))));
            if (items == null) items = new File[0];
            Arrays.sort(items, Comparator.comparing((File f) -> !f.isDirectory())
                    .thenComparing(File::getName, String.CASE_INSENSITIVE_ORDER));
            File[] files = items;
            runOnUiThread(() -> {
                if (isDestroyed() || page != CHOOSE || !current.equals(dir)) return;
                if (files.length == 0) {
                    list.setVisibility(View.GONE);
                    paragraph("No ZIP files or folders here. Try another location.");
                    return;
                }
                list.setAdapter(new ArrayAdapter<File>(this, android.R.layout.simple_list_item_1, files) {
                    @Override public View getView(int i, View convert, ViewGroup parent) {
                        TextView text = (TextView) super.getView(i, convert, parent);
                        File file = files[i];
                        text.setText(file.getName());
                        text.setTextColor(INK);
                        text.setTextSize(16);
                        text.setCompoundDrawablesWithIntrinsicBounds(file.isDirectory() ?
                                android.R.drawable.ic_menu_agenda : android.R.drawable.ic_menu_save, 0, 0, 0);
                        text.setCompoundDrawablePadding(dp(12));
                        return text;
                    }
                });
                list.setOnItemClickListener((p, v, i, id) -> {
                    if (files[i].isDirectory()) browse(files[i]);
                    else review(files[i]);
                });
            });
        });
    }

    private void review(File file) {
        begin(REVIEW, "Windows setup");
        selection = file;
        heading("Import this Mac installation?");
        paragraph(file.getName() + "  ·  " + android.text.format.Formatter.formatFileSize(this, file.length()));
        location();
        paragraph("Windows will start from this folder on future launches. Keep the ZIP as a backup and shut down Windows before editing its files.");
        action("Import and start Windows", v -> install(file));
        secondary("Choose another ZIP", v -> browse(current));
    }

    private void writeSetting(String name, String value) throws IOException {
        File temp = new File(getFilesDir(), name + ".tmp");
        try (FileOutputStream stream = new FileOutputStream(temp)) {
            stream.write(value.getBytes(StandardCharsets.UTF_8));
            stream.getFD().sync();
        }
        if (!temp.renameTo(new File(getFilesDir(), name))) throw new IOException("Unable to save startup settings.");
    }

    private void install(File source) {
        if (importing) return;
        importing = true;
        begin(IMPORT, "Windows setup");
        heading("Preparing Windows");
        location();
        ProgressBar bar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        bar.setIndeterminate(true);
        bar.setMax(1000);
        panel.addView(bar, new LinearLayout.LayoutParams(-1, dp(18)));
        TextView progress = label("Checking files…", 15, false);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        worker.execute(() -> {
            try {
                if (source == null) MacMachine.validate(home);
                else MacMachine.install(source, home, (done, total) -> runOnUiThread(() -> {
                    if (isDestroyed()) return;
                    if (total > 0) {
                        bar.setIndeterminate(false);
                        bar.setProgress((int)(1000.0 * done / total));
                    }
                    progress.setText(android.text.format.Formatter.formatFileSize(this, done) +
                            (total > 0 ? " of " + android.text.format.Formatter.formatFileSize(this, total) : " copied"));
                }));
                if (source != null || !new File(getFilesDir(), "launch").isFile())
                    writeSetting("launch", "desktop");
                writeSetting("machine.path", home.getAbsolutePath());
                runOnUiThread(() -> {
                    if (!isDestroyed() && !isFinishing()) startWindows();
                });
            } catch (IOException | RuntimeException e) {
                runOnUiThread(() -> {
                    if (isDestroyed()) return;
                    importing = false;
                    getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                    if (e instanceof SecurityException || !Environment.isExternalStorageManager()) {
                        permission("Check storage access and the ZIP location.");
                        return;
                    }
                    begin(REVIEW, "Windows setup");
                    heading("Import failed");
                    warning(e instanceof IOException && e.getMessage() != null ? e.getMessage() :
                            "Check that the ZIP is complete and the installation is closed.");
                    action("Choose another ZIP", v -> browse(current));
                    if (home.exists()) secondary("Check installation", v -> existing());
                });
            }
        });
    }

    private void back() {
        if (importing) return;
        if (page == CHOOSE && !current.equals(root)) browse(current.getParentFile());
        else if (page == REVIEW && selection != null) browse(current);
        else finish();
    }

    private LinearLayout panelLayout() {
        LinearLayout view = new LinearLayout(this);
        view.setOrientation(LinearLayout.VERTICAL);
        view.setBackgroundColor(0xffefefea);
        view.setPadding(dp(22), dp(12), dp(22), dp(18));
        return view;
    }

    private void begin(int screen, String caption) {
        page = screen;
        selection = null;
        FrameLayout rootView = new FrameLayout(this);
        rootView.setBackgroundColor(0xff007e7e);
        rootView.setOnApplyWindowInsetsListener((view, insets) -> {
            android.graphics.Insets edges = insets.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
            int pad = dp(12);
            view.setPadding(pad + edges.left, pad + edges.top, pad + edges.right, pad + edges.bottom);
            return insets;
        });
        LinearLayout dialog = new LinearLayout(this);
        dialog.setOrientation(LinearLayout.VERTICAL);
        dialog.setBackgroundColor(0xffefefea);
        dialog.setElevation(dp(8));
        int width = Math.min(dp(550), getResources().getDisplayMetrics().widthPixels - dp(24));
        rootView.addView(dialog, new FrameLayout.LayoutParams(width, screen == CHOOSE ? -1 : -2, Gravity.CENTER));
        TextView title = new TextView(this);
        title.setText("Neo98   /   " + caption);
        title.setTextColor(Color.WHITE);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        title.setTextSize(16);
        title.setPadding(dp(16), dp(11), dp(16), dp(11));
        title.setBackground(new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT, new int[]{0xff001568, 0xff1673b8}));
        dialog.addView(title);
        panel = panelLayout();
        if (screen == CHOOSE) dialog.addView(panel, new LinearLayout.LayoutParams(-1, 0, 1));
        else {
            ScrollView scroll = new ScrollView(this);
            scroll.addView(panel);
            dialog.addView(scroll);
        }
        setContentView(rootView);
    }

    private int dp(int size) { return Math.round(size * getResources().getDisplayMetrics().density); }

    private TextView label(String text, int size, boolean bold) {
        TextView view = new TextView(this);
        view.setText(text);
        view.setTextSize(size);
        view.setTextColor(INK);
        if (bold) view.setTypeface(Typeface.DEFAULT_BOLD);
        view.setPadding(0, dp(6), 0, dp(6));
        panel.addView(view);
        return view;
    }

    private void heading(String text) { label(text, 23, true); }
    private void paragraph(String text) { label(text, 15, false); }
    private void warning(String text) { label(text, 15, true).setTextColor(0xff972d17); }
    private void location() { label("Internal storage / Documents / Neo98", 16, true).setTextColor(BLUE); }

    private LinearLayout row() {
        LinearLayout row = new LinearLayout(this);
        panel.addView(row);
        return row;
    }

    private void option(LinearLayout row, String name, View.OnClickListener click) {
        Button button = new Button(this);
        button.setText(name);
        button.setAllCaps(false);
        button.setTextSize(13);
        button.setOnClickListener(click);
        row.addView(button, new LinearLayout.LayoutParams(0, -2, 1));
    }

    private void action(String name, View.OnClickListener click) {
        Button button = new Button(this);
        button.setText(name);
        button.setTextColor(Color.WHITE);
        button.setTextSize(16);
        button.setAllCaps(false);
        button.setBackgroundTintList(android.content.res.ColorStateList.valueOf(BLUE));
        button.setOnClickListener(click);
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(-1, -2);
        params.topMargin = dp(12);
        panel.addView(button, params);
    }

    private void secondary(String name, View.OnClickListener click) {
        Button button = new Button(this);
        button.setText(name);
        button.setAllCaps(false);
        button.setOnClickListener(click);
        panel.addView(button);
    }
}
