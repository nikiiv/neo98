// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.app.Dialog;
import android.content.SharedPreferences;
import android.content.res.ColorStateList;
import android.graphics.Color;
import android.graphics.Rect;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.InsetDrawable;
import android.graphics.drawable.LayerDrawable;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.KeyEvent;
import android.view.View;
import android.view.WindowManager;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.widget.CheckBox;
import android.widget.LinearLayout;
import android.widget.SeekBar;
import android.widget.ScrollView;
import android.widget.TextView;
import android.window.OnBackInvokedDispatcher;

import java.util.ArrayList;

final class MachinePanel extends Dialog {
    private static final int SILVER = 0xffc0c0c0, BLUE = 0xff000080;
    private static final int MACHINE = 0, GAMING = 1, NETWORK = 2, SYSTEM = 3, STATES = 4;
    private static final String[] TABS = {"Machine", "Gaming", "Network", "System", "Save states"};
    final MachineActivity host;
    private final SharedPreferences settings;
    private final ArrayList<View> rows = new ArrayList<>();
    private long[] slotTimes;
    private String sessionDrive = "", sessionDisc = "";
    private boolean sessionReadonly;

    private int tabCount() { return slotTimes == null ? TABS.length - 1 : TABS.length; }
    private boolean paused, exclusive, missingD, missingE, busy;
    private int tab;
    private LinearLayout frame, body;
    private String adapter = "Checking…";
    private String message = "";

    MachinePanel(MachineActivity host, SharedPreferences settings) {
        super(host, android.R.style.Theme_Material_Light_NoActionBar);
        this.host = host;
        this.settings = settings;
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        setCancelable(false);
        getWindow().setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
    }

    private int dp(int size) {
        return Math.round(size * host.getResources().getDisplayMetrics().density);
    }

    private LinearLayout box(int direction) {
        LinearLayout layout = new LinearLayout(host);
        layout.setOrientation(direction);
        return layout;
    }

    private TextView label(String name, boolean bold) {
        TextView view = new TextView(host);
        view.setText(name);
        view.setTextSize(15);
        view.setTextColor(Color.BLACK);
        view.setGravity(Gravity.CENTER_VERTICAL);
        view.setPadding(dp(9), dp(4), dp(9), dp(4));
        if (bold) view.setTypeface(Typeface.DEFAULT_BOLD);
        return view;
    }

    private void bevel(TextView view, boolean pressed) {
        GradientDrawable edge = new GradientDrawable();
        edge.setColor(pressed ? BLUE : SILVER);
        edge.setStroke(dp(1), pressed ? BLUE : 0xff787878);
        view.setBackground(edge);
        int ink = pressed ? Color.WHITE : Color.BLACK;
        view.setTextColor(new ColorStateList(new int[][]{{-android.R.attr.state_enabled}, {}},
                new int[]{0xff626262, ink}));
        if (view instanceof CheckBox) ((CheckBox)view).setButtonTintList(ColorStateList.valueOf(ink));
        if (pressed) {
            GradientDrawable ring = new GradientDrawable();
            ring.setStroke(dp(1), Color.WHITE, dp(1), dp(2));
            view.setForeground(new InsetDrawable(ring, dp(3)));
        } else view.setForeground(null);
    }

    private void focusChanged(View view, TextView label, boolean focused) {
        bevel(label, focused);
        if (!focused) return;
        if (!subpage && !building) lastRow[tab][page[tab]] = rows.indexOf(view);
        hints();
        // Request after layout as well, including the caption of a focused slider.
        view.post(() -> {
            if (view.isFocused() && view.isAttachedToWindow())
                view.requestRectangleOnScreen(new Rect(0, label.getTop() - view.getTop(),
                        view.getWidth(), view.getHeight()), true);
        });
    }

    private void action(TextView view, Runnable run) {
        view.setFocusable(true);
        view.setOnClickListener(v -> { if (!busy) run.run(); });
        view.setOnFocusChangeListener((v, focused) -> focusChanged(v, view, focused));
        view.setMinimumHeight(dp(43));
        bevel(view, false);
        rows.add(view);
    }

    TextView button(String name, Runnable run) {
        TextView view = label(name, false);
        action(view, run);
        view.setPadding(dp(14), 0, dp(14), 0);
        view.setOnHoverListener((v, event) -> {
            if (editing == null && v.isHovered() && v.isEnabled()) v.requestFocus();
            return false;
        });
        body.addView(view, -1, -2);
        // Confirmations, the picker and controller submenus put a safe action first.
        if (subpage && rows.size() == 1) view.requestFocusFromTouch();
        return view;
    }

    CheckBox check(String name, boolean value) {
        CheckBox view = new CheckBox(host);
        view.setText(name);
        view.setTextSize(15);
        view.setChecked(value);
        action(view, () -> {});
        body.addView(view, -1, -2);
        return view;
    }

    private void option(String name, String key, String command, boolean fallback) {
        check(name, settings.getBoolean(key, fallback)).setOnCheckedChangeListener((v, checked) -> {
            settings.edit().putBoolean(key, checked).apply();
            host.send(command, "", checked);
        });
    }

    private static final String[] MACHINE_PAGES = {"Operations", "Input", "Drives", "View"};
    private static final String[] GAMING_PAGES = {"Gamepad", "DOS"};
    private static final String[] SYSTEM_PAGES = {"Video", "CPU"};
    private static final String[][] PAGES = {MACHINE_PAGES, GAMING_PAGES, null, SYSTEM_PAGES, null};
    private final int[] page = new int[TABS.length];
    private final int[][] lastRow = new int[TABS.length][];
    private boolean building, slotGrid;
    private LinearLayout tabs, pages;
    private TextView hint;
    private SeekBar editing;
    private java.util.function.Consumer<Boolean> finishAdjustment;
    private final java.util.EnumMap<SystemOption, CheckBox> switches = new java.util.EnumMap<>(SystemOption.class);
    private TextView restart;

    private void bootOptions(SystemOption... options) {
        for (SystemOption option : options) {
            CheckBox view = check(option.label, false);
            if (option.parent != null) view.setPadding(dp(16), 0, 0, 0);
            switches.put(option, view);
            view.setOnClickListener(v -> {
                settings.edit().putBoolean(option.key, view.isChecked()).apply();
                refreshOptions();
            });
        }
    }

    private void refreshOptions() {
        java.util.EnumSet<SystemOption> selected = SystemOption.read(settings::getBoolean, host.launchOptions.contains(SystemOption.RESOLUTION));
        switches.forEach((option, view) -> {
            boolean available = option.parent == null || selected.contains(option.parent);
            view.setEnabled(available);
            view.setAlpha(available ? 1f : .45f);
            view.setChecked(selected.contains(option));
        });
        boolean pending = !selected.equals(host.launchOptions);
        restart.setVisibility(pending ? View.VISIBLE : View.GONE);
        rows.remove(restart);
        if (pending) rows.add(restart);
    }

    private void systemSettings() {
        if (page[SYSTEM] == 1) {
            heading("FEX translation");
            bootOptions(SystemOption.EXITS);
            note("Keep time-slice checks small by sharing exit code across blocks.");
            bootOptions(SystemOption.SHORT);
            note("Limit blocks to 64 instructions instead of 300. This can reduce compilation time but slow some programs.");
            heading("Scheduling");
            bootOptions(SystemOption.IDLE);
            note("Wake Windows in time for the next guest deadline.");
        } else {
            heading("Display");
            bootOptions(SystemOption.RESOLUTION);
            note("Clear to use the resolution saved in Windows. Games can still switch modes.");
            option("Show FPS counter", "fps", "fps", host.launchFps);
            heading("Vulkan");
            bootOptions(SystemOption.CACHE);
            note("Reuse pipelines between launches to reduce first-use stutter.");
            bootOptions(SystemOption.BATCH, SystemOption.STRIPS, SystemOption.DISJOINT, SystemOption.SETS,
                        SystemOption.BINDINGS, SystemOption.DESCRIPTORS, SystemOption.VERTICES, SystemOption.CLEAR);
            heading("Frame output");
            bootOptions(SystemOption.COLOR, SystemOption.COPY, SystemOption.SCALE, SystemOption.POLLS);
        }
        note("Changes apply on the next Windows start or state load. The FPS counter updates immediately.");
    }

    void note(String text) {
        TextView view = label(text, false);
        view.setTextSize(14);
        view.setTextColor(0xff303030);
        view.setTextIsSelectable(false);
        body.addView(view);
    }

    void heading(String text) {
        TextView view = label(text, true);
        view.setTextColor(BLUE);
        view.setPadding(dp(9), dp(10), 0, dp(5));
        body.addView(view);
    }

    private void strip(String[] labels, int count, boolean main) {
        LinearLayout line = box(LinearLayout.HORIZONTAL);
        line.setBaselineAligned(false);
        if (main) tabs = line;
        else pages = line;
        for (int i = 0; i < count; ++i) {
            int index = i;
            fixed(line, labels[i], () -> select(main ? index : tab, main ? page[index] : index),
                    i == (main ? tab : page[tab]));
        }
        frame.addView(line);
    }

    private Drawable tabFace(boolean selected) {
        // Light falls from the top left. Reverse both edges for the latched button.
        int dark = 0xff404040, shadow = 0xff808080, light = 0xffdfdfdf;
        LayerDrawable face = new LayerDrawable(new Drawable[]{
                new ColorDrawable(selected ? Color.WHITE : dark),
                new ColorDrawable(selected ? dark : Color.WHITE),
                new ColorDrawable(selected ? light : shadow),
                new ColorDrawable(selected ? shadow : light),
                new ColorDrawable(selected ? light : SILVER)});
        int edge = dp(1);
        face.setLayerInset(1, 0, 0, edge, edge);
        face.setLayerInset(2, edge, edge, edge, edge);
        face.setLayerInset(3, edge, edge, 2 * edge, 2 * edge);
        face.setLayerInset(4, 2 * edge, 2 * edge, 2 * edge, 2 * edge);
        return face;
    }

    private void fixed(LinearLayout line, String text, Runnable click, boolean selected) {
        TextView view = label(text, selected);
        view.setGravity(Gravity.CENTER);
        view.setSingleLine();
        view.setHorizontallyScrolling(false);
        view.setAutoSizeTextTypeUniformWithConfiguration(9, 15, 1, android.util.TypedValue.COMPLEX_UNIT_SP);
        view.setMinimumHeight(dp(40));
        int offset = selected ? dp(1) : 0;
        view.setPadding(dp(4) + offset, 2 * offset, dp(4) - offset, 0);
        view.setOnClickListener(v -> { if (!busy && !subpage) click.run(); });
        view.setFocusable(false);
        view.setSelected(selected);
        view.setBackground(tabFace(selected));
        line.addView(view, new LinearLayout.LayoutParams(0, -2, 1));
    }

    @Override public void onAttachedToWindow() {
        super.onAttachedToWindow();
        getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                OnBackInvokedDispatcher.PRIORITY_DEFAULT, this::back);
    }

    private void display(boolean chip) {
        host.pad.test(false);
        if (isShowing()) dismiss();
        Window window = getWindow();
        window.setDimAmount(chip ? 0 : .45f);
        if (chip) window.addFlags(WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL);
        else window.clearFlags(WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL);
        window.setGravity(chip ? Gravity.TOP | Gravity.END : Gravity.CENTER);
        frame = box(LinearLayout.VERTICAL);
        frame.setBackgroundColor(SILVER);
        frame.setPadding(dp(3), dp(3), dp(3), dp(3));
        setContentView(frame);
        show();
        android.graphics.Rect bounds = host.getWindowManager().getCurrentWindowMetrics().getBounds();
        window.setLayout(chip ? -2 : Math.min(dp(540), bounds.width() - dp(16)),
                chip ? -2 : Math.min(dp(648), bounds.height() - dp(16)));
        window.setDecorFitsSystemWindows(false);
        WindowInsetsController bars = window.getInsetsController();
        bars.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
        bars.hide(WindowInsets.Type.systemBars());
        if (chip) {
            body = null;
            TextView resume = label("Paused · Tap to resume", true);
            resume.setMinHeight(dp(44));
            resume.setBackgroundColor(BLUE);
            resume.setTextColor(Color.WHITE);
            resume.setOnClickListener(v -> finish("resume"));
            frame.addView(resume);
        } else {
            tab = MACHINE;
            java.util.Arrays.fill(page, 0);
            for (int i = 0; i < TABS.length; i++)
                lastRow[i] = new int[PAGES[i] == null ? 1 : PAGES[i].length];
            render();
        }
    }

    private void render() {
        host.pad.stopRepeat();
        endAdjustment(false);
        building = true;
        slotGrid = false;
        if (testing) host.pad.test(false);
        testing = false;
        monitor = null;
        subpage = false;
        frame.removeAllViews();
        LinearLayout title = box(LinearLayout.HORIZONTAL);
        title.setBackgroundColor(BLUE);
        TextView name = label("Neo98", true);
        name.setTextColor(Color.WHITE);
        title.addView(name, new LinearLayout.LayoutParams(0, -1, 1));
        TextView close = label("×", true);
        close.setContentDescription("Close menu");
        close.setTextSize(21);
        close.setGravity(Gravity.CENTER);
        bevel(close, false);
        close.setOnClickListener(v -> back());
        close.setFocusable(false);
        title.addView(close, dp(42), dp(36));
        frame.addView(title);
        strip(TABS, tabCount(), true);
        rows.clear();
        switches.clear();
        pages = null;
        if (PAGES[tab] != null) strip(PAGES[tab], PAGES[tab].length, false);
        ScrollView scroll = new ScrollView(host);
        scroll.setFocusable(false);
        body = box(LinearLayout.VERTICAL);
        body.setPadding(dp(5), dp(5), dp(5), dp(5));
        scroll.addView(body);
        frame.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));
        if (tab == MACHINE) {
            if (!message.isEmpty()) note(message);
            if (page[MACHINE] == 0) operations();
            else if (page[MACHINE] == 1) input();
            else if (page[MACHINE] == 2) drives();
            else heading("Coming soon");
        } else if (tab == NETWORK) {
            network();
        } else if (tab == SYSTEM) {
            systemSettings();
        } else if (tab == GAMING && page[GAMING] == 0) {
            gamepad();
        } else if (tab == STATES) {
            saveStates();
        } else {
            heading("Coming soon");
        }
        hint = label("", false);
        hint.setGravity(Gravity.CENTER);
        hint.setSingleLine();
        hint.setHorizontallyScrolling(false);
        hint.setAutoSizeTextTypeUniformWithConfiguration(8, 14, 1, android.util.TypedValue.COMPLEX_UNIT_SP);
        frame.addView(hint, -1, dp(30));
        LinearLayout footer = box(LinearLayout.HORIZONTAL);
        footer.setGravity(Gravity.END);
        if (tab == SYSTEM) {
            restart = label("Restart Windows to apply…", false);
            restart.setGravity(Gravity.CENTER);
            action(restart, () -> confirm(false));
            footer.addView(restart, new LinearLayout.LayoutParams(0, -2, 1));
            refreshOptions();
        }
        TextView done = label("Close", false);
        done.setGravity(Gravity.CENTER);
        done.setMinHeight(dp(42));
        bevel(done, false);
        done.setOnClickListener(v -> back());
        done.setFocusable(false);
        footer.addView(done, dp(108), -2);
        frame.addView(footer);
        building = false;
        int previous = lastRow[tab][page[tab]];
        if (previous < 0 || previous >= rows.size() || !rows.get(previous).isEnabled()) previous = 0;
        move(previous, 1);
        // A newly shown dialog may still be in touch mode until attached.
        if (!frame.isAttachedToWindow()) frame.post(() -> {
            if (isShowing() && body != null && getWindow().getCurrentFocus() == null) move(0, 1);
        });
        hints();
    }

    private void hints() {
        if (building || hint == null) return;
        if (testing) hint.setText("B  Back to settings");
        else if (editing != null) hint.setText("← →  Adjust      A  Apply      B  Cancel");
        else if (subpage) hint.setText("↑ ↓  Navigate      A  Select      B  Back");
        else if (slotGrid) hint.setText("LB/RB  Tabs     ← →  Save/Load     ↑ ↓  Slot     A  Select     B  Back");
        else {
            String pagesHint = PAGES[tab] == null ? "" : "← →  Pages     ";
            String action = getWindow().getCurrentFocus() instanceof SeekBar ? "Adjust" : "Select";
            String controls = rows.isEmpty() ? "" : "↑ ↓  Navigate     A  " + action + "     ";
            hint.setText("LB/RB  Tabs     " + pagesHint + controls + "B  Back");
        }
    }

    private boolean testing, subpage;
    private TextView monitor;

    void deviceChanged() {
        if (testing) readout();
        else if (isShowing() && body != null && tab == GAMING && page[GAMING] == 0) render();
    }

    private void slider(String name, int min, int max, int value, java.util.function.IntConsumer update) {
        TextView title = label(name + "   " + value + "%", false);
        body.addView(title);
        SeekBar slider = new SeekBar(host);
        slider.setMin(min);
        slider.setMax(max);
        slider.setProgress(value);
        slider.setKeyProgressIncrement(1);
        slider.setContentDescription(name);
        slider.setFocusable(true);
        slider.setMinimumHeight(dp(40));
        slider.setOnFocusChangeListener((v, focused) -> focusChanged(v, title, focused));
        Runnable apply = () -> {
            update.accept(slider.getProgress());
            host.pad.tune();
        };
        slider.setOnClickListener(v -> {
            int original = slider.getProgress();
            editing = slider;
            finishAdjustment = accept -> {
                if (accept) apply.run();
                else slider.setProgress(original);
                title.setText(name + "   " + slider.getProgress() + "%");
            };
            title.setText(name + "   ← " + original + "% →");
            hints();
        });
        slider.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar bar, int level, boolean user) {
                title.setText(name + (editing == bar ? "   ← " + level + "% →" : "   " + level + "%"));
                if (editing != bar) apply.run();
            }
            @Override public void onStartTrackingTouch(SeekBar bar) {}
            @Override public void onStopTrackingTouch(SeekBar bar) {}
        });
        body.addView(slider, -1, -2);
        rows.add(slider);
    }

    private void endAdjustment(boolean accept) {
        if (editing == null) return;
        finishAdjustment.accept(accept);
        editing = null;
        finishAdjustment = null;
        hints();
    }

    private String hatLabel(GamepadState state) {
        return "Use D-pad as buttons " + (state.baseButtons() + 1) + "–" + (state.baseButtons() + 4)
                + " instead of the POV hat";
    }

    private void gamepad() {
        Gamepad pad = host.pad;
        GamepadState s = pad.state;
        note(pad.connection());
        button("Select controller…", () -> {
            clearBody();
            heading("Use one controller");
            button("Back", this::render);
            java.util.ArrayList<android.view.InputDevice> devices = pad.devices();
            if (devices.isEmpty()) note("Pair an Xbox controller in Android and wake it up.");
            for (android.view.InputDevice device : devices)
                button(device.getName() + "  #" + device.getId(), () -> pad.select(device));
        });
        check("Show controller in Windows", pad.enabled).setOnCheckedChangeListener(
                (v, on) -> pad.configure(on, s.flight, s.triggerButtons));
        int modeRow = rows.size();
        button(s.flight ? "Flight Stick   →   Switch to Gamepad" : "Gamepad   →   Switch to Flight Stick", () -> {
            pad.configure(pad.enabled, !s.flight, s.triggerButtons);
            render();
            rows.get(modeRow).requestFocusFromTouch();
        });
        note(s.flight ? "Left stick rolls and pitches. Right stick steers the rudder and adjusts throttle."
                : "Left stick controls X/Y. Right stick controls Z/R.");
        CheckBox triggers = check("Also use LT and RT as buttons 11 and 12", s.triggerButtons);
        CheckBox hat = s.flight ? check(hatLabel(s), s.hatButtons) : null;
        triggers.setOnCheckedChangeListener((v, on) -> {
            pad.configure(pad.enabled, s.flight, on);
            if (hat != null) hat.setText(hatLabel(s));
        });
        if (hat != null) hat.setOnCheckedChangeListener((v, on) -> pad.setHatButtons(on));
        button("Test input…", () -> {
            clearBody();
            pad.test(true);
            testing = true;
            hints();
            button("Back to settings  (B)", this::render);
            monitor = label("", false);
            monitor.setTypeface(Typeface.MONOSPACE);
            body.addView(monitor);
            readout();
        });
        slider("Left dead zone", 0, 40, s.leftZone, value -> s.leftZone = value);
        slider("Right dead zone", 0, 40, s.rightZone, value -> s.rightZone = value);
        slider("Trigger threshold", 10, 100, s.threshold, value -> s.threshold = value);
        note("Hold View + Menu for ½ second to open. LB/RB change tabs. Left/right change pages. A edits a slider. B cancels.");
        note("A/B/X/Y = 1–4, LB/RB = 5–6, View/Menu = 7–8, stick clicks = 9–10.");
        note(s.flight ? "Button order: Up, Right, Down, Left. Diagonals press two buttons together."
                : "The D-pad controls the eight-way POV hat.");
        note("Reopen the game if it saved the previous layout.");
    }

    void readout() {
        if (!testing || monitor == null) return;
        GamepadState s = host.pad.display();
        StringBuilder text = new StringBuilder(host.pad.connection()).append("\n\n");
        String[] names = s.flight ? new String[]{"Roll", "Pitch", "Throttle", "Rudder", "LT", "RT"} :
                new String[]{"Left X", "Left Y", "Right X", "Right Y", "LT", "RT"};
        for (int i = 0; i < 6; i++)
            text.append(String.format(java.util.Locale.US, "%-9s %5d\n", names[i], s.axes[i]));
        if (s.useHatButtons()) text.append("\nD-pad buttons\n");
        else text.append("\nPOV   ").append(s.pov == 65535 ? "Centered" : s.pov / 100 + "°").append("\n");
        String[] buttons = {"A","B","X","Y","LB","RB","View","Menu","LS","RS","LT","RT"};
        String[] hat = {"Up", "Right", "Down", "Left"};
        for (int i = 0; i < s.buttonCount(); i++) {
            if (i % 3 == 0) text.append('\n');
            String name = i < s.baseButtons() ? buttons[i] : hat[i - s.baseButtons()];
            text.append(String.format(java.util.Locale.US, "%2d %-5s ", i + 1,
                    (s.buttons & (1 << i)) != 0 ? name : "·"));
        }
        monitor.setText(text);
    }

    private TextView wirelessNote;

    void networkChanged() {
        if (tab == NETWORK && isShowing() && wirelessNote != null)
            wirelessNote.setText(host.wireless.summary());
    }

    private void network() {
        option("Internet connected", "online", "online", true);
        option("Allow LAN connections", "lan", "lan", false);
        note("LAN applies to new listening ports. Restart any running game server.");
        CheckBox wifi = check("Wi-Fi in Windows", settings.getBoolean("wifi", false));
        wifi.setOnCheckedChangeListener((v, enabled) -> {
            settings.edit().putBoolean("wifi", enabled).apply();
            host.send("wifi", "", enabled);
            host.wireless.enable(enabled);
        });
        wirelessNote = label(host.wireless.summary(), false);
        wirelessNote.setTextSize(14);
        body.addView(wirelessNote);
        note("Join or change networks in Android. Nearby Wi-Fi names require precise location access.");
        button("Android Wi-Fi settings…", host.wireless::settings);
        note("Network adapter: " + adapter);
    }

    private void cell(LinearLayout line, String text, Runnable click, float weight, boolean header) {
        TextView view = label(text, header);
        view.setGravity(Gravity.CENTER);
        view.setSingleLine();
        view.setHorizontallyScrolling(false);
        view.setAutoSizeTextTypeUniformWithConfiguration(10, 15, 1, android.util.TypedValue.COMPLEX_UNIT_SP);
        if (header) view.setTextColor(BLUE);
        else if (click != null) action(view, click);
        else if (weight == 1) {
            bevel(view, false);
            view.setMinimumHeight(dp(43));
            view.setEnabled(false);
            view.setTextColor(0xff626262);
            rows.add(view); // Keep the two columns aligned even for unavailable loads.
        }
        line.addView(view, new LinearLayout.LayoutParams(0, -2, weight));
    }

    private void slotAction(String action, String slot, boolean replace) {
        close();
        paused = false;
        host.send(action, slot, replace);
    }

    private void saveSlot(String slot, String stamp, boolean occupied) {
        if (!occupied) {
            slotAction("saveState", slot, false);
            return;
        }
        clearBody();
        heading("Replace " + slot + "?");
        note("The state from " + stamp + " will be replaced by the current session.");
        button("Cancel", this::render);
        button("Replace", () -> slotAction("saveState", slot, true));
    }

    private void saveStates() {
        if (!sessionDrive.isEmpty() || !sessionDisc.isEmpty()) {
            heading("Return to the saved drives first");
            note("Snapshots include the private C: and D: drives. External media remains outside the snapshot.");
            if (!sessionDrive.isEmpty()) button("Return to Internal D:", () -> request("drive", "", false));
            if (!sessionDisc.isEmpty()) button("Eject CD-ROM", () -> request("disc", "", true));
            if (!message.isEmpty()) note(message);
            return;
        }
        slotGrid = true;
        LinearLayout header = box(LinearLayout.HORIZONTAL);
        cell(header, "Save", null, 1, true);
        cell(header, "Load", null, 1, true);
        cell(header, "Timestamp", null, 2, true);
        body.addView(header);
        java.text.SimpleDateFormat format = new java.text.SimpleDateFormat(
                "yyyy-MM-dd HH:mm:ss", java.util.Locale.ROOT);
        for (int i = 0; i < slotTimes.length; ++i) {
            String slot = "Slot " + (i + 1);
            long time = slotTimes[i];
            String stamp = time == 0 ? "Empty" : format.format(new java.util.Date(Math.abs(time) * 1000));
            LinearLayout line = box(LinearLayout.HORIZONTAL);
            line.setGravity(Gravity.CENTER_VERTICAL);
            line.setBaselineAligned(false);
            cell(line, "Save " + (i + 1), () -> saveSlot(slot, stamp, time != 0), 1, false);
            cell(line, "Load " + (i + 1), time > 0 ? () -> slotAction("loadState", slot, false) : null, 1, false);
            cell(line, time < 0 ? stamp + " · Unavailable" : stamp, null, 2, false);
            body.addView(line);
        }
        note("Private session. Loading restarts Neo98 and restores the saved drives.");
    }

    private void operations() {
        button("Restart…", () -> confirm(false));
        button("Restart in safe mode…", () -> confirm(true));
        button("Write crash report", () -> request("report", "", false));
        button(paused ? "Resume" : "Pause", () -> finish(paused ? "resume" : "pause"));
        option("Pause when Neo98 loses focus", "focus", "auto", true);
        heading("Power");
        button("Shut down Windows…", () -> finish("shutdown"));
    }

    private void input() {
        option("Open menu with Ctrl+Alt+M", "shortcut", "shortcut", true);
        button("Release mouse", () -> finish("release")).setEnabled(exclusive);
        button("Send Ctrl+Alt+Delete", () -> finish("delete"));
        button("Send Alt+F4", () -> finish("closeApp"));
    }

    private void drives() {
        if (slotTimes != null) note("Media changes last for this session. Writes to external folders are permanent.");
        heading("CD-ROM E:");
        String disc = slotTimes == null ? settings.getString("disc", "") : sessionDisc;
        note(missingE ? "Unavailable · " + disc : disc.isEmpty() ? "Empty" : disc + " · Read-only");
        button(missingE ? "Locate CD-ROM…" : "Mount image or folder…", () -> browse(false));
        if (!disc.isEmpty()) button("Eject CD-ROM", () -> request("disc", "", true));
        heading("Drive D:");
        String drive = slotTimes == null ? settings.getString("drive", "") : sessionDrive;
        boolean readonly = slotTimes == null ? settings.getBoolean("readonly", false) : sessionReadonly;
        note(missingD ? "Using Internal D: · Unavailable folder " + drive :
                drive.isEmpty() ? "Internal D: · Documents/" + BuildConfig.MACHINE_FOLDER + "/D" :
                        drive + (readonly ? " · Read-only" : " · Read/write"));
        button(missingD ? "Locate folder…" : "Choose folder…", () -> browse(true));
        if (!drive.isEmpty()) button("Return to Internal D:", () -> request("drive", "", false));
    }

    private void select(int index, int section) {
        tab = index;
        page[tab] = section;
        message = "";
        render();
    }

    void cancelPicker() { render(); }
    LinearLayout content() { return body; }

    private void clearBody() {
        host.pad.stopRepeat();
        subpage = true;
        slotGrid = false;
        tabs.setVisibility(View.GONE);
        if (pages != null) pages.setVisibility(View.GONE);
        hints();
        if (tab == SYSTEM) restart.setVisibility(View.GONE);
        ScrollView scroll = (ScrollView)body.getParent();
        scroll.removeAllViews();
        body = box(LinearLayout.VERTICAL);
        scroll.addView(body);
        rows.clear();
        scroll.scrollTo(0, 0);
    }

    private void confirm(boolean safe) {
        clearBody();
        heading(safe ? "Restart in safe mode?" : "Restart Windows?");
        note("Unsaved work will be lost. Windows will start at the desktop.");
        button("Cancel", this::render);
        button("Restart", () -> request("boot", "", safe));
    }

    private void browse(boolean drive) {
        new MediaPicker(this, drive).roots();
    }

    void folder(String name) {
        clearBody();
        heading(name);
    }

    void request(String action, String path, boolean flag) {
        busy = true;
        host.send(action, path, flag);
    }

    void update(String event, String text, boolean value) {
        if (event.equals("stateLab")) {
            String[] times = text.split(",");
            slotTimes = new long[times.length];
            for (int i = 0; i < times.length; ++i) slotTimes[i] = Long.parseLong(times[i]);
            if (isShowing() && body != null && !subpage && editing == null) render();
            return;
        }
        if (event.equals("adapter")) {
            adapter = text;
            if (isShowing() && tab == NETWORK && body != null) render();
            return;
        }
        if (event.equals("open")) {
            message = "";
            busy = false;
            paused = value;
            exclusive = text.equals("captured");
            display(false);
            return;
        }
        if (event.equals("missingD") || event.equals("missingE")) {
            if (event.equals("missingD")) missingD = true;
            else missingE = true;
            android.widget.Toast.makeText(host, event.equals("missingD") ? "D: unavailable. Using Internal D:" :
                    "E: unavailable. Locate the disc in Machine.", android.widget.Toast.LENGTH_LONG).show();
            return;
        }
        busy = false;
        if (event.equals("drive") || event.equals("disc")) {
            boolean drive = event.equals("drive");
            if (drive) missingD = false;
            else missingE = false;
            if (slotTimes == null) {
                SharedPreferences.Editor edit = settings.edit().putString(event, text);
                if (drive) edit.putBoolean("readonly", value);
                edit.apply();
            } else if (drive) {
                sessionDrive = text;
                sessionReadonly = value;
            } else sessionDisc = text;
            message = drive ? "Drive D: updated." : text.isEmpty() ? "CD-ROM ejected." : "CD-ROM mounted on E:.";
        } else if (event.equals("report")) {
            message = "Report saved in " + text;
        } else message = text;
        render();
    }

    void close() {
        endAdjustment(false);
        if (isShowing()) dismiss();
        host.pad.test(false);
        testing = false;
        monitor = null;
        rows.clear();
        body = null;
    }

    private void finish(String action) {
        close();
        host.send(action);
        paused = action.equals("pause") || (action.equals("close") && paused);
        if (paused) display(true);
    }

    private void back() {
        if (busy) return;
        if (editing != null) { endAdjustment(false); return; }
        if (subpage) { render(); return; }
        if (paused && body == null) host.send("open");
        else finish("close");
    }

    @Override public boolean dispatchTouchEvent(MotionEvent event) {
        if (event.getActionMasked() == MotionEvent.ACTION_DOWN) {
            host.pad.stopRepeat();
            endAdjustment(false);
        }
        return super.dispatchTouchEvent(event);
    }

    @Override public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        if (!focused) host.pad.stopRepeat();
    }

    @Override public boolean dispatchGenericMotionEvent(android.view.MotionEvent event) {
        return host.pad.handle(event) || super.dispatchGenericMotionEvent(event);
    }

    @Override public boolean dispatchKeyEvent(KeyEvent event) {
        if (host.pad.handle(event)) return true;
        int key = event.getKeyCode();
        if (key == KeyEvent.KEYCODE_BACK) return super.dispatchKeyEvent(event);
        if (event.getAction() != KeyEvent.ACTION_DOWN || busy) return true;
        if (event.getRepeatCount() > 0 && key != KeyEvent.KEYCODE_DPAD_DOWN &&
                key != KeyEvent.KEYCODE_DPAD_UP) return true;
        if (body == null && key == KeyEvent.KEYCODE_M && event.isCtrlPressed() && event.isAltPressed()
                && settings.getBoolean("shortcut", true)) host.send("open");
        if (key == KeyEvent.KEYCODE_TAB && event.isCtrlPressed())
            key = event.isShiftPressed() ? KeyEvent.KEYCODE_BUTTON_L1 : KeyEvent.KEYCODE_BUTTON_R1;
        return navigate(key);
    }

    private void move(int next, int stride) {
        while (next >= 0 && next < rows.size()) {
            View row = rows.get(next);
            if (row.isEnabled()) {
                row.requestFocusFromTouch();
                return;
            }
            next += stride;
        }
    }

    boolean navigate(int key) {
        if (busy) return true;
        boolean activate = key == KeyEvent.KEYCODE_ENTER || key == KeyEvent.KEYCODE_DPAD_CENTER ||
                key == KeyEvent.KEYCODE_SPACE;
        boolean horizontal = key == KeyEvent.KEYCODE_DPAD_LEFT || key == KeyEvent.KEYCODE_DPAD_RIGHT;
        int step = key == KeyEvent.KEYCODE_DPAD_LEFT || key == KeyEvent.KEYCODE_DPAD_UP ? -1 : 1;
        if (key == KeyEvent.KEYCODE_ESCAPE) back();
        else if (body == null) {
            if (activate) finish("resume");
        } else if (testing) {
            if (activate) render();
        } else if (editing != null) {
            if (horizontal) editing.incrementProgressBy(step);
            if (activate) endAdjustment(true);
        } else if (key == KeyEvent.KEYCODE_BUTTON_L1 || key == KeyEvent.KEYCODE_BUTTON_R1) {
            if (!subpage) {
                int next = Math.floorMod(tab + (key == KeyEvent.KEYCODE_BUTTON_L1 ? -1 : 1), tabCount());
                select(next, page[next]);
            }
        } else if (horizontal && !subpage && PAGES[tab] != null) {
            select(tab, Math.floorMod(page[tab] + step, PAGES[tab].length));
        } else if (!rows.isEmpty() && (activate || (horizontal && slotGrid) ||
                key == KeyEvent.KEYCODE_DPAD_UP || key == KeyEvent.KEYCODE_DPAD_DOWN)) {
            int current = rows.indexOf(getWindow().getCurrentFocus());
            if (current < 0) move(0, 1);
            else if (horizontal && slotGrid) {
                int other = current ^ 1;
                if (rows.get(other).isEnabled()) rows.get(other).requestFocusFromTouch();
            } else if (activate) rows.get(current).performClick();
            else {
                int stride = slotGrid ? 2 * step : step;
                move(current + stride, stride);
            }
        }
        return true;
    }
}
