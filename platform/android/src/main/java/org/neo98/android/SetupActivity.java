// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.app.Activity;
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
import java.util.Locale;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class SetupActivity extends Activity {
    private static final int ACCESS = 1, CHOOSE = 2, REVIEW = 3, IMPORT = 4, INSTALL = 5;
    private static final int INK = 0xff132c43, BLUE = 0xff00377d;
    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private File root, home, current, selection;
    private LinearLayout panel;
    private int page;
    private boolean waiting, importing;
    private String extension;
    private TextView status;
    private SetupScreen screen;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT, this::back);
        root = Environment.getExternalStorageDirectory();
        home = new File(root, Environment.DIRECTORY_DOCUMENTS + "/" + BuildConfig.MACHINE_FOLDER);
        current = new File(root, Environment.DIRECTORY_DOWNLOADS);
        if (state != null) {
            current = new File(state.getString("folder", current.getPath()));
            waiting = state.getBoolean("waiting");
            extension = state.getString("extension");
        }
    }

    @Override protected void onSaveInstanceState(Bundle state) {
        super.onSaveInstanceState(state);
        state.putString("folder", current.getPath());
        state.putBoolean("waiting", waiting);
        state.putString("extension", extension);
    }

    @Override protected void onResume() {
        super.onResume();
        if (InstallService.pending()) {
            if (!importing) showInstallation();
            InstallService.attach(observer);
            if (screen != null && importing) screen.watch();
            return;
        }
        if (importing) return;
        if (!Environment.isExternalStorageManager()) {
            permission(waiting ? "Return to Settings and allow Neo98 to manage files to continue." : null);
        } else if (page == ACCESS || page == 0) {
            if (home.exists()) {
                try {
                    MacMachine.validate(home);
                    File location = new File(getFilesDir(), "machine.path");
                    if (location.isFile() && location.length() < 4096 && new File(getFilesDir(), "launch").isFile() &&
                            home.getAbsolutePath().equals(readSetting(location)))
                        startWindows();
                    else existing();
                } catch (IOException | SecurityException problem) {
                    recovery(problem.getMessage());
                }
            } else if (new File(getFilesDir(), "machine.path").exists()) {
                existing();
            } else {
                sources();
            }
        }
        waiting = false;
    }

    @Override protected void onPause() {
        if (screen != null) screen.pause();
        InstallService.detach(observer);
        super.onPause();
    }

    @Override protected void onDestroy() {
        worker.shutdownNow();
        super.onDestroy();
    }

    private void startWindows() {
        try {
            MacMachine.internalDrive(home);
            startActivity(new Intent(this, MachineActivity.class));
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
        paragraph("Allow All files access so Neo98 can browse for your Windows ISO or Mac ZIP and read and write the Windows drive in shared storage.");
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
        try {
            MacMachine.validate(home);
        } catch (IOException | SecurityException e) {
            recovery(e.getMessage());
            return;
        }
        begin(REVIEW, "Windows setup");
        location();
        heading("Use this installation?");
        paragraph("This folder contains a Windows drive and registry. Open it only if you recognize its contents.");
        action("Use this installation", v -> install(null));
        secondary("Close", v -> finish());
    }

    private void recovery(String message) {
        begin(REVIEW, "Windows setup");
        location();
        heading("Check your installation");
        if (message != null) warning(message);
        paragraph("Restore C and C.registry together here. To start over, move the old folder somewhere safe first.");
        action("Check again", v -> {
            if (home.exists()) existing();
            else sources();
        });
        secondary("Close", v -> finish());
    }

    private void sources() {
        begin(REVIEW, "Windows setup");
        heading("Set up Windows 98");
        location();
        paragraph("Use your Windows 98 Second Edition CD image and product key, or import an installation from a closed machine.");
        action("Install from ISO", v -> choose(".iso"));
        secondary("Import a Mac ZIP", v -> choose(".zip"));
    }

    private void choose(String type) {
        extension = type;
        browse(current);
    }

    private boolean fromIso() { return ".iso".equals(extension); }

    private void browse(File folder) {
        if (!Environment.isExternalStorageManager()) {
            permission(null);
            return;
        }
        if (!folder.isDirectory() || (!folder.equals(root) && !folder.toPath().startsWith(root.toPath())))
            folder = root;
        current = folder;
        begin(CHOOSE, fromIso() ? "Select an ISO" : "Select a ZIP");
        TextView title = label(current.equals(root) ? "Internal storage" :
                "Internal storage / " + current.getPath().substring(root.getPath().length() + 1), 18, true);
        title.setSingleLine();
        title.setEllipsize(TextUtils.TruncateAt.START);
        LinearLayout row = row();
        if (!current.equals(root)) option(row, "Up", v -> browse(current.getParentFile()));
        option(row, "Downloads", v -> browse(new File(root, Environment.DIRECTORY_DOWNLOADS)));
        option(row, "Internal storage", v -> browse(root));
        option(row, "Back", v -> sources());
        if (fromIso()) paragraph("Select a full Windows 98 SE ISO. You can keep the original file in Downloads.");
        else paragraph("Close Neo98 on your Mac and compress its folder in Finder. Copy the ZIP to this device.");
        File dir = current;
        String filter = extension;
        ListView list = new ListView(this);
        list.setBackgroundColor(Color.WHITE);
        panel.addView(list, new LinearLayout.LayoutParams(-1, 0, 1));
        worker.execute(() -> {
            File[] items = StorageBrowser.list(dir, filter);
            File[] files = items == null ? new File[0] : items;
            runOnUiThread(() -> {
                if (isDestroyed() || page != CHOOSE || !filter.equals(extension) || !current.equals(dir)) return;
                if (files.length == 0) {
                    list.setVisibility(View.GONE);
                    paragraph("No matching files or folders here. Try another location.");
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
        if (fromIso()) {
            heading("Install Windows 98 SE?");
            paragraph(file.getName());
            location();
            paragraph("Enter your 25-character product key. Setup accepts the Windows license agreement on your behalf. Setup can take over an hour. You can return to Neo98 to check progress.");
            EditText field = new EditText(this);
            field.setHint("Product key (dashes optional)");
            field.setTextSize(15);
            field.setSingleLine(true);
            field.setImportantForContentCapture(View.IMPORTANT_FOR_CONTENT_CAPTURE_NO);
            field.setPrivateImeOptions("noMicrophoneKey");
            field.setInputType(android.text.InputType.TYPE_CLASS_TEXT |
                    android.text.InputType.TYPE_TEXT_VARIATION_PASSWORD);
            field.setSaveEnabled(false);
            field.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(32)});
            field.setImportantForAutofill(View.IMPORTANT_FOR_AUTOFILL_NO);
            field.setImeOptions(android.view.inputmethod.EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING);
            panel.addView(field);
            action("Accept license and install", v -> {
                String value = field.getText().toString().toUpperCase(Locale.ROOT).replace("-", "").replace(" ", "");
                if (!value.matches("[A-Z0-9]{25}")) {
                    field.setError("Enter all 25 letters and numbers.");
                    return;
                }
                field.getText().clear();
                beginInstallation(file, value.toCharArray());
            });
            secondary("Choose another ISO", v -> browse(current));
            return;
        }
        heading("Import this Mac installation?");
        paragraph(file.getName() + "  ·  " + android.text.format.Formatter.formatFileSize(this, file.length()));
        location();
        paragraph("Windows will start from this folder on future launches. Keep the ZIP as a backup and shut down Windows before editing its files.");
        action("Import and start Windows", v -> install(file));
        secondary("Choose another ZIP", v -> browse(current));
    }

    private String readSetting(File file) throws IOException {
        return new String(java.nio.file.Files.readAllBytes(file.toPath()), StandardCharsets.UTF_8).trim();
    }

    private void writeSetting(String name, String value) throws IOException {
        File temp = new File(getFilesDir(), name + ".tmp");
        try (FileOutputStream stream = new FileOutputStream(temp)) {
            stream.write(value.getBytes(StandardCharsets.UTF_8));
            stream.getFD().sync();
        }
        if (!temp.renameTo(new File(getFilesDir(), name))) throw new IOException("Unable to save startup settings.");
    }

    private final InstallService.Listener observer = new InstallService.Listener() {
        @Override public void progress(String message, long done) {
            if (screen != null && done > 0) screen.pause();
            status.setText(done > 0 ? message + " " + android.text.format.Formatter.formatFileSize(SetupActivity.this, done)
                    : message);
        }

        @Override public void finished(String problem) {
            if (screen != null) screen.pause();
            importing = false;
            getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            if (problem == null) {
                try {
                    MacMachine.validate(home);
                    writeSetting("launch", "desktop");
                    writeSetting("machine.path", home.getAbsolutePath());
                    startWindows();
                    return;
                } catch (IOException e) {
                    problem = e.getMessage();
                }
            }
            showFailure(problem);
        }
    };

    private void showFailure(String error) {
        if (home.exists()) {
            existing();
            warning(error);
            return;
        }
        if (!Environment.isExternalStorageManager()) {
            permission("Return to Settings and allow Neo98 to access shared storage.");
            return;
        }
        begin(REVIEW, "Windows setup");
        heading("Windows setup stopped");
        warning(error);
        action("Choose another source", v -> sources());
    }

    private void beginInstallation(File file, char[] key) {
        try {
            InstallService.start(this, file, home, key);
            showInstallation();
            InstallService.attach(observer);
        } catch (IOException failure) {
            showFailure(failure.getMessage());
        }
    }

    private void showInstallation() {
        importing = true;
        begin(INSTALL, "Windows setup");
        screen.watch();
        heading("Installing Windows 98");
        location();
        ProgressBar spinner = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        spinner.setIndeterminate(true);
        panel.addView(spinner, new LinearLayout.LayoutParams(-1, dp(18)));
        status = label("Checking the CD…", 16, false);
        secondary("Cancel installation", v -> {
            status.setText("Cancelling Windows setup…");
            v.setEnabled(false);
            InstallService.cancel();
        });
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
                MacMachine.Progress updates = (done, total) -> runOnUiThread(() -> {
                    if (isDestroyed()) return;
                    if (total > 0) {
                        bar.setIndeterminate(false);
                        bar.setProgress((int)(1000.0 * done / total));
                    }
                    progress.setText(android.text.format.Formatter.formatFileSize(this, done) +
                            (total > 0 ? " of " + android.text.format.Formatter.formatFileSize(this, total) : " copied"));
                });
                if (source == null) MacMachine.validate(home);
                else MacMachine.install(source, home, updates);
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
                        permission("Check storage access and the installation source.");
                        return;
                    }
                    begin(REVIEW, "Windows setup");
                    heading("Import failed");
                    warning(e instanceof IOException && e.getMessage() != null ? e.getMessage() :
                            "Check that the ZIP is complete and the installation is closed.");
                    action("Choose another ZIP", v -> choose(".zip"));
                    secondary("Choose another source", v -> sources());
                    if (home.exists()) secondary("Check installation", v -> existing());
                });
            }
        });
    }

    private void back() {
        if (importing) return;
        if (page == CHOOSE && !current.equals(root)) browse(current.getParentFile());
        else if (page == CHOOSE) sources();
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
        this.screen = null;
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
        if (screen == INSTALL) {
            this.screen = new SetupScreen(this, dialog, worker);
            rootView.addView(this.screen, new FrameLayout.LayoutParams(-1, -1, Gravity.CENTER));
        } else {
            rootView.addView(dialog, new FrameLayout.LayoutParams(width, screen == CHOOSE ? -1 : -2, Gravity.CENTER));
        }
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
            if (this.screen != null) dialog.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));
            else dialog.addView(scroll);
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
    private void location() { label("Internal storage / Documents / " + BuildConfig.MACHINE_FOLDER, 16, true).setTextColor(BLUE); }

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
