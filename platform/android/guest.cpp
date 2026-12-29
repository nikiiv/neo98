// SPDX-License-Identifier: GPL-2.0-or-later
// Native host services use the same runtime access as the Linux window adapter.
#define private public
#include "../../src/x86_app.h"
#undef private
#include "../../src/usb_keys.h"
#include "../../tools/linux_session.h"
#ifdef NEO98_STATE_PROBE
#include "../../tools/host_states_linux.h"
#include "state_slots.h"
#endif
#include "../../tools/guest_screen_scale.h"
#include "../../tools/host_vulkan.h"
#include "../../src/gpu_backend.h"
#ifdef NEO98_TIMINGS
#include "performance.h"
#endif
#ifdef NEO98_DX_PROBE
#include "dx_probe.h"
#endif
#include "audio.h"
#include "frame_overlay.h"
#include "desktop_scale.h"
#include "../../tools/joystick_capture.h"
#include "machine_controls.h"
#include "machine_media.h"
#include <android/input.h>
#include "pointer_motion.h"
#include <android/log.h>
#include <android/native_activity.h>
#include <android/window.h>
#include <android/looper.h>
#include <sys/eventfd.h>
#include <unistd.h>
#include <android/keycodes.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>
#include <sys/stat.h>
#include <fstream>

#include "fex_counters.h"

namespace
{
struct View
{
    int x, y, width, height;
    View(int w, int h, int guest_width, int guest_height)
    {
        GuestScreenScale::PictureInWindow(w, h, guest_width, guest_height, x, y, width, height);
    }
};

// Share the display transform in both directions. USER publishes BGRA32.
bool Paint(ANativeWindow *window, const unsigned char *bits, int width, int height,
           bool desktop, bool fast_scale, const std::optional<AndroidFrames::Rates> &rates)
{
    ANativeWindow_Buffer out{};
#ifdef NEO98_TIMINGS
    AndroidProfile::Scope timingPaint(AndroidProfile::paint);
    const auto lockStart = AndroidProfile::Clock::now();
#endif
    if (!bits || width < 1 || height < 1 || ANativeWindow_lock(window, &out, nullptr))
        return false;
#ifdef NEO98_TIMINGS
    AndroidProfile::lock.Record((AndroidProfile::Clock::now() - lockStart).count());
    const auto scaleStart = AndroidProfile::Clock::now();
#endif
    View view(out.width, out.height, width, height);
    auto pixels = static_cast<uint32_t *>(out.bits);
    for (int y = 0; y < out.height; ++y)
    {
        auto row = pixels + y * out.stride;
        if (y < view.y || y >= view.y + view.height)
            std::fill_n(row, out.width, 0xff000000u);
        else
        {
            std::fill_n(row, view.x, 0xff000000u);
            std::fill(row + view.x + view.width, row + out.width, 0xff000000u);
        }
    }
    AndroidFrames::Scale(pixels + view.y * out.stride + view.x, out.stride, view.width, view.height,
                         bits, width, height, desktop, fast_scale);
    if (rates)
        AndroidFrames::Draw(static_cast<uint32_t *>(out.bits), out.stride, view.x, view.y,
                            view.width, view.height, *rates);
#ifdef NEO98_TIMINGS
    AndroidProfile::scale.Record((AndroidProfile::Clock::now() - scaleStart).count());
    AndroidProfile::Scope timingPost(AndroidProfile::post);
#endif
    return ANativeWindow_unlockAndPost(window) == 0;
}

// BufferQueue may stall lock or post for an entire physical refresh.
// Keep only the newest completed image. The guest owns USER's pixels and
// the presenter owns the Android buffer until it has posted that image.
class Presenter
{
  public:
    Presenter(ANativeWindow *surface, bool fast)
        : window(surface), fast_scale(fast), worker(&Presenter::Run, this) {}
    ~Presenter()
    {
        {
            std::lock_guard lock(mutex);
            closing = true;
        }
        ready.notify_one();
        worker.join();
    }

    void Publish(const unsigned char *bits, int width, int height,
                 bool desktop, std::optional<AndroidFrames::Rates> rates)
    {
        if (!bits || width <= 0 || height <= 0) return;
        {
            std::lock_guard lock(mutex);
#ifdef NEO98_TIMINGS
            if (w) ++AndroidProfile::replaced;
            next_present = latest;
            AndroidProfile::Scope timingPublish(AndroidProfile::publish);
#endif
            pending.assign(bits, bits + size_t(width) * height * 4);
            pending_rates = rates;
            pending_desktop = desktop;
            w = width;
            h = height;
        }
        ready.notify_one();
    }

#ifdef NEO98_TIMINGS
    unsigned latest = 0; // guest worker
#endif
    std::atomic<unsigned> displayed{0};
    std::atomic<bool> retry{false};

  private:
    void Run()
    {
        std::vector<unsigned char> image;
        for (;;)
        {
            std::unique_lock lock(mutex);
            ready.wait(lock, [&] { return closing || w; });
            if (closing) return;
            int width = w, height = h;
#ifdef NEO98_TIMINGS
            unsigned sequence = next_present;
#endif
            auto rates = pending_rates;
            bool desktop = pending_desktop;
            image.swap(pending);
            w = 0;
            lock.unlock();
            if (Paint(window, image.data(), width, height, desktop, fast_scale, rates))
            {
#ifdef NEO98_TIMINGS
                if (sequence == last_present) ++AndroidProfile::repeats;
                else ++AndroidProfile::distinct_posts;
                last_present = sequence;
#endif
                ++displayed;
            }
            else retry = true;
        }
    }

    ANativeWindow *window;
    const bool fast_scale;
    std::mutex mutex;
    std::condition_variable ready;
    bool closing = false;
    int w = 0, h = 0;
#ifdef NEO98_TIMINGS
    unsigned next_present = 0, last_present = 0;
#endif
    bool pending_desktop = false;
    std::vector<unsigned char> pending;
    std::optional<AndroidFrames::Rates> pending_rates;
    std::thread worker;
};

unsigned Usage(int code)
{
    if (code >= AKEYCODE_A && code <= AKEYCODE_Z) return code - AKEYCODE_A + 4;
    if (code >= AKEYCODE_1 && code <= AKEYCODE_9) return code - AKEYCODE_1 + 30;
    if (code >= AKEYCODE_F1 && code <= AKEYCODE_F12) return code - AKEYCODE_F1 + 58;
    switch (code)
    {
    case AKEYCODE_0: return 39;
    case AKEYCODE_ENTER: return 40;
    case AKEYCODE_ESCAPE: return 41;
    case AKEYCODE_DEL: return 42;
    case AKEYCODE_TAB: return 43;
    case AKEYCODE_SPACE: return 44;
    case AKEYCODE_FORWARD_DEL: return 76;
    case AKEYCODE_DPAD_RIGHT: return 79;
    case AKEYCODE_DPAD_LEFT: return 80;
    case AKEYCODE_DPAD_DOWN: return 81;
    case AKEYCODE_DPAD_UP: return 82;
    case AKEYCODE_MINUS: return 45;
    case AKEYCODE_EQUALS: return 46;
    case AKEYCODE_LEFT_BRACKET: return 47;
    case AKEYCODE_RIGHT_BRACKET: return 48;
    case AKEYCODE_BACKSLASH: return 49;
    case AKEYCODE_SEMICOLON: return 51;
    case AKEYCODE_APOSTROPHE: return 52;
    case AKEYCODE_GRAVE: return 53;
    case AKEYCODE_COMMA: return 54;
    case AKEYCODE_PERIOD: return 55;
    case AKEYCODE_SLASH: return 56;
    case AKEYCODE_CAPS_LOCK: return 57;
    case AKEYCODE_INSERT: return 73;
    case AKEYCODE_MOVE_HOME: return 74;
    case AKEYCODE_PAGE_UP: return 75;
    case AKEYCODE_MOVE_END: return 77;
    case AKEYCODE_PAGE_DOWN: return 78;
    case AKEYCODE_CTRL_LEFT: return 224;
    case AKEYCODE_SHIFT_LEFT: return 225;
    case AKEYCODE_ALT_LEFT: return 226;
    case AKEYCODE_META_LEFT: return 227;
    case AKEYCODE_CTRL_RIGHT: return 228;
    case AKEYCODE_SHIFT_RIGHT: return 229;
    case AKEYCODE_ALT_RIGHT: return 230;
    case AKEYCODE_META_RIGHT: return 231;
    default: return 0;
    }
}

// Edge-to-edge layout alone lets the system bars intercept desktop taps.
// Request immersive mode on the activity thread each time focus returns.
void Immersive(ANativeActivity *activity)
{
    auto *env = activity->env;
    if (env->PushLocalFrame(8) != JNI_OK) return;
    auto getWindow = env->GetMethodID(env->GetObjectClass(activity->clazz), "getWindow", "()Landroid/view/Window;");
    auto window = env->CallObjectMethod(activity->clazz, getWindow);
    auto getController = env->GetMethodID(env->GetObjectClass(window), "getInsetsController",
                                          "()Landroid/view/WindowInsetsController;");
    auto controller = env->CallObjectMethod(window, getController);
    if (controller)
    {
        auto type = env->FindClass("android/view/WindowInsets$Type");
        auto bars = env->GetStaticMethodID(type, "systemBars", "()I");
        auto cls = env->FindClass("android/view/WindowInsetsController");
        auto transient = env->GetStaticFieldID(cls, "BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE", "I");
        auto behavior = env->GetMethodID(cls, "setSystemBarsBehavior", "(I)V");
        auto hide = env->GetMethodID(cls, "hide", "(I)V");
        env->CallVoidMethod(controller, behavior, env->GetStaticIntField(cls, transient));
        env->CallVoidMethod(controller, hide, env->CallStaticIntMethod(type, bars));
    }
    env->PopLocalFrame(nullptr);
}

// Only the guest worker reads DirectInput state. Window methods belong to
// NativeActivity's UI thread. Wake its looper on transitions, not every frame.
struct PointerCapture
{
    ANativeActivity *activity;
    int fd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    std::atomic<bool> wanted{false};
    bool focused = false, requested = false;

    void Apply()
    {
        const bool capture = focused && wanted.load();
        if (capture == requested) return;
        auto *env = activity->env;
        if (env->PushLocalFrame(8) != JNI_OK) return;
        auto windowMethod = env->GetMethodID(env->GetObjectClass(activity->clazz), "getWindow", "()Landroid/view/Window;");
        auto window = env->CallObjectMethod(activity->clazz, windowMethod);
        auto decorMethod = env->GetMethodID(env->GetObjectClass(window), "getDecorView", "()Landroid/view/View;");
        auto decor = env->CallObjectMethod(window, decorMethod);
        auto method = env->GetMethodID(env->GetObjectClass(decor),
                                       capture ? "requestPointerCapture" : "releasePointerCapture", "()V");
        env->CallVoidMethod(decor, method);
        env->PopLocalFrame(nullptr);
        requested = capture;
    }

    static int Changed(int fd, int, void *data)
    {
        eventfd_t count;
        if (eventfd_read(fd, &count) == 0) static_cast<PointerCapture *>(data)->Apply();
        return 1;
    }

    explicit PointerCapture(ANativeActivity *a) : activity(a)
    {
        if (fd < 0 || ALooper_addFd(ALooper_forThread(), fd, ALOOPER_POLL_CALLBACK, ALOOPER_EVENT_INPUT,
                                    Changed, this) < 0)
            __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Cannot register pointer capture callback");
    }

    void Set(bool capture)
    {
        if (wanted.exchange(capture) != capture && fd >= 0 && eventfd_write(fd, 1) != 0)
            __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Cannot schedule pointer capture");
    }

    ~PointerCapture()
    {
        if (fd >= 0)
        {
            ALooper_removeFd(ALooper_forThread(), fd);
            close(fd);
        }
    }
};

struct Guest
{
    AndroidMachine::Controls controls;
    bool focused = true, ignore_mouse = false;
    int reboot = 0;
    bool multi_touch = false;
    AndroidPointer::SecondaryTap secondary;
    bool pending_position = false;
    int pending_x = 0, pending_y = 0;
    PointerCapture capture;
    explicit Guest(ANativeActivity *a) : capture(a), activity(a) {}

    ANativeActivity *activity;
    std::string folder, machine, program;
    std::string arguments, desktop;
    unsigned refresh = HostRefresh::Usual;
    bool measure = false;
    std::mutex guard;
    ANativeWindow *window = nullptr;
    std::unique_ptr<Presenter> presenter;
    AInputQueue *queue = nullptr;
    bool resumed = false, redraw = true;
    int x = 0, y = 0;
    AndroidPointer::Motion pointer;
    AndroidPointer::Relative relative;
    int pad_device = -1;
    bool portrait_pad = false;
    bool steering = false;
    unsigned held = 0, press_pending = 0;
    bool release_pending = false;
    std::chrono::steady_clock::time_point next_button;
    unsigned modifiers = 0;
    bool held_keys[224] = {};
    std::atomic<bool> stop{false};
    std::thread worker;

    // A polled guest samples the pointer before it looks for the button
    // edge. Give it a motion packet, a press and a release on separate
    // turns, even for an Android tap that arrives entirely in one batch.
    void Button(X86::Application &app, unsigned buttons)
    {
        if (buttons && pending_position)
        {
            pending_position = false;
            Motion(app, x - pending_x, y - pending_y);
        }
        Gdi::POINT stationary{};
        held = buttons;
        app.MouseButtons(x, y, buttons, &stationary);
        if (buttons) next_button = std::chrono::steady_clock::now() + std::chrono::milliseconds(48);
        if (measure)
            __android_log_print(ANDROID_LOG_INFO, "Neo98", "button=%u guest=%d,%d exclusive=%d",
                                buttons, x, y, X86::Application::DinputMouseExclusive());
    }

    void ReleasePointer(X86::Application &app)
    {
        pointer.Reset();
        relative = {};
        pending_position = steering = release_pending = false;
        press_pending = 0;
        if (held) Button(app, 0);
    }

    void Motion(X86::Application &app, int dx, int dy)
    {
        Gdi::POINT delta{dx, dy};
        app.MouseButtons(x, y, held, &delta);
        if (measure && pointer.exclusive)
            __android_log_print(ANDROID_LOG_INFO, "Neo98", "relative source=%s at=%d,%d delta=%d,%d",
                                pointer.mouse ? "mouse" : "touch", x, y, dx, dy);
    }

    void TickButton(X86::Application &app)
    {
        if (std::chrono::steady_clock::now() < next_button) return;
        if (pending_position)
        {
            pending_position = false;
            Motion(app, x - pending_x, y - pending_y);
            return;
        }
        if (press_pending)
        {
            Button(app, press_pending);
            press_pending = 0;
        }
        else if (release_pending)
        {
            release_pending = false;
            Button(app, 0);
        }
    }

    // Captured touchpads expose their sensor axes, unlike a screen-space
    // mouse. Query the pad ranges once per device on the native worker.
    bool PortraitPad(int id)
    {
        auto *vm = activity->vm;
        JNIEnv *env = nullptr;
        bool attach = vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) == JNI_EDETACHED;
        if (attach && vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return false;
        if (!env) return false;
        float width = 0, height = 0;
        if (env->PushLocalFrame(8) == JNI_OK)
        {
            auto deviceClass = env->FindClass("android/view/InputDevice");
            auto getDevice = env->GetStaticMethodID(deviceClass, "getDevice", "(I)Landroid/view/InputDevice;");
            auto device = env->CallStaticObjectMethod(deviceClass, getDevice, id);
            if (device)
            {
                auto range = env->GetMethodID(deviceClass, "getMotionRange", "(II)Landroid/view/InputDevice$MotionRange;");
                auto length = [&](int axis) {
                    auto r = env->CallObjectMethod(device, range, axis, AINPUT_SOURCE_TOUCHPAD);
                    if (!r) return 0.f;
                    auto size = env->GetMethodID(env->GetObjectClass(r), "getRange", "()F");
                    return env->CallFloatMethod(r, size);
                };
                width = length(AMOTION_EVENT_AXIS_X);
                height = length(AMOTION_EVENT_AXIS_Y);
            }
            env->PopLocalFrame(nullptr);
        }
        if (attach) vm->DetachCurrentThread();
        if (measure)
            __android_log_print(ANDROID_LOG_INFO, "Neo98", "touchpad device=%d range=%gx%g", id, width, height);
        return width > 0 && height > width;
    }

    // Android and the guest use the same low bits for left and right.
    // Some devices send only button edges, others also send DOWN and UP.
    static unsigned MouseState(AInputEvent *event, int action)
    {
        constexpr unsigned mask = AMOTION_EVENT_BUTTON_PRIMARY | AMOTION_EVENT_BUTTON_SECONDARY;
        unsigned buttons = AMotionEvent_getButtonState(event) & mask;
        if (action == AMOTION_EVENT_ACTION_BUTTON_PRESS)
            buttons |= AMotionEvent_getActionButton(event) & mask;
        if (action == AMOTION_EVENT_ACTION_BUTTON_RELEASE)
            buttons &= ~AMotionEvent_getActionButton(event);
        return buttons;
    }

    bool Captured(X86::Application &app, AInputEvent *event, int action, bool pad, const View &view)
    {
        if (!X86::Application::DinputMouseExclusive()) return true;
        int sw, sh, depth;
        User::ScreenMode(sw, sh, depth);
        if (sw < 1 || sh < 1) return false;
        int id = AInputEvent_getDeviceId(event);
        if (!pointer.exclusive || !pointer.mouse || pointer.device != id ||
            pointer.width != sw || pointer.height != sh)
        {
            ReleasePointer(app);
            x = sw / 2;
            y = sh / 2;
            pointer.Move(id, true, true, true, sw, sh, x, y, x, y);
        }
        const unsigned buttons = MouseState(event, action);
        if (buttons && (buttons != held || release_pending))
        {
            relative.pad_tap = false;
            press_pending = 0;
            if (held && release_pending) Button(app, 0);
            release_pending = false;
            Button(app, buttons);
        }
        else if (!buttons && held)
            release_pending = true;

        // API 36 can capture a touchpad in absolute device coordinates.
        // Track the first contact until lift. Extra fingers cancel a tap.
        if (pad)
        {
            if (pad_device != id)
            {
                pad_device = id;
                portrait_pad = PortraitPad(id);
            }
            relative.portrait_pad = portrait_pad;
            float px = AMotionEvent_getX(event, 0), py = AMotionEvent_getY(event, 0);
            if (action == AMOTION_EVENT_ACTION_DOWN)
                relative.StartPad(px, py);
            if (buttons || AMotionEvent_getPointerCount(event) > 1)
                relative.pad_tap = false;
            if ((action == AMOTION_EVENT_ACTION_MOVE || action == AMOTION_EVENT_ACTION_UP) &&
                AMotionEvent_getPointerCount(event) == 1)
            {
                auto step = relative.MovePad(px, py, sw, sh, view.width, view.height, x, y);
                if (step.x || step.y) Motion(app, step.x, step.y);
            }
            if (action == AMOTION_EVENT_ACTION_POINTER_UP &&
                (AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) == 0)
                relative.EndPad();
            if (action == AMOTION_EVENT_ACTION_UP && relative.EndPad() &&
                AMotionEvent_getEventTime(event) - AMotionEvent_getDownTime(event) < 150000000 &&
                !held && !press_pending)
            {
                Button(app, 1);
                release_pending = true;
            }
        }
        else if (action == AMOTION_EVENT_ACTION_MOVE || action == AMOTION_EVENT_ACTION_HOVER_MOVE)
        {
            const size_t count = AMotionEvent_getHistorySize(event);
            double dx = AMotionEvent_getX(event, 0), dy = AMotionEvent_getY(event, 0);
            for (size_t i = 0; i < count; ++i)
            {
                dx += AMotionEvent_getHistoricalX(event, 0, i);
                dy += AMotionEvent_getHistoricalY(event, 0, i);
            }
            auto step = relative.Move(dx, dy, sw, sh, view.width, view.height, x, y);
            if (step.x || step.y) Motion(app, step.x, step.y);
        }
        return true;
    }

    void OpenMenu(X86::Application &app)
    {
        if (controls.menu) return;
        capture.Set(false);
        ReleasePointer(app);
        controls.menu = true;
        controls.Notify(activity, "open", X86::Application::DinputMouseExclusive() && !controls.released ? "captured" : "", controls.manual);
    }

    // A cover normally supplies Android mouse buttons. Under pointer
    // capture the same pad can send unprocessed finger contacts instead.
    bool Gesture(X86::Application &app, AInputEvent *event, int action)
    {
        const int source = AInputEvent_getSource(event);
        const bool screen = (source & AINPUT_SOURCE_TOUCHSCREEN) == AINPUT_SOURCE_TOUCHSCREEN;
        const bool pad = (source & AINPUT_SOURCE_TOUCHPAD) == AINPUT_SOURCE_TOUCHPAD ||
                         ((source & AINPUT_SOURCE_MOUSE) == AINPUT_SOURCE_MOUSE &&
                          AMotionEvent_getToolType(event, 0) == AMOTION_EVENT_TOOL_TYPE_FINGER);
        if (!screen && !pad) return false;
        if (action == AMOTION_EVENT_ACTION_DOWN)
        {
            multi_touch = secondary.possible = false;
            return false;
        }
        const size_t count = AMotionEvent_getPointerCount(event);
        auto contact = [&](size_t i) {
            return AndroidPointer::SecondaryTap::Contact{AMotionEvent_getPointerId(event, i),
                AMotionEvent_getX(event, i), AMotionEvent_getY(event, i)};
        };
        if (action == AMOTION_EVENT_ACTION_POINTER_DOWN)
        {
            for (size_t i = 0; i < count; ++i)
                if (AMotionEvent_getToolType(event, i) != AMOTION_EVENT_TOOL_TYPE_FINGER)
                    return multi_touch;
            const bool pair = count == 2 && !multi_touch && !held &&
                              !AMotionEvent_getButtonState(event) &&
                              (press_pending || (pad && relative.pad_tap));
            secondary.possible = false;
            if (pair) secondary.Start(contact(0), contact(1));
            if (!multi_touch) ReleasePointer(app);
            multi_touch = true;
            if (screen && count == 3) OpenMenu(app);
        }
        if (!multi_touch) return false;
        if (action == AMOTION_EVENT_ACTION_BUTTON_PRESS || action == AMOTION_EVENT_ACTION_BUTTON_RELEASE)
        {
            secondary.possible = false;
            return false;
        }
        if (secondary.possible)
            for (size_t i = 0; i < count; ++i) secondary.Track(contact(i));
        if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL)
        {
            multi_touch = false;
            if (action == AMOTION_EVENT_ACTION_UP && !controls.manual &&
                secondary.Finish(AMotionEvent_getEventTime(event) - AMotionEvent_getDownTime(event)))
            {
                // Desktop uses the original DOWN location. A relative game
                // keeps its current software cursor for either tap.
                if (!X86::Application::DinputMouseExclusive())
                {
                    Gdi::POINT at{};
                    User::CursorPosition(&at);
                    Motion(app, x - at.x, y - at.y);
                }
                press_pending = 2;
                release_pending = true;
                next_button = std::chrono::steady_clock::now();
            }
        }
        return true;
    }

    bool Input(X86::Application &app, AInputEvent *event, int width, int height)
    {
        // Return controller events to the window so both NativeActivity
        // and the menu dialog use the same Android device and axis mapping.
        const int source = AInputEvent_getSource(event);
        if ((source & AINPUT_SOURCE_GAMEPAD) == AINPUT_SOURCE_GAMEPAD ||
            (source & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK ||
            source == AINPUT_SOURCE_DPAD)
            return false;
        if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY)
        {
            bool down = AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_DOWN;
            int code = AKeyEvent_getKeyCode(event);
            int meta = AKeyEvent_getMetaState(event);
            if (code == AKEYCODE_BACK ||
                (controls.shortcut && code == AKEYCODE_M &&
                 (meta & (AMETA_CTRL_ON | AMETA_ALT_ON)) == (AMETA_CTRL_ON | AMETA_ALT_ON)))
            {
                if (down && !AKeyEvent_getRepeatCount(event)) OpenMenu(app);
                return true;
            }
            unsigned usage = Usage(code);
            if (!usage) return false;
            if (usage >= 224)
            {
                const auto bit = 1u << (usage - 224);
                if (down) modifiers |= bit;
                else modifiers &= ~bit;
                app.KeyboardModifiers(modifiers);
                return true;
            }
            auto key = UsbKeys::Map(usage, 0x409, true);
            if (!key.vk) return false;
            held_keys[usage] = down;
            app.RawKey(key.vk, 0, down, key.scan, key.extended);
            return true;
        }
        if (AInputEvent_getType(event) != AINPUT_EVENT_TYPE_MOTION) return false;
        int action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
        if (Gesture(app, event, action)) return true;
        if (action == AMOTION_EVENT_ACTION_CANCEL)
        {
            ReleasePointer(app);
            return true;
        }
        if (action == AMOTION_EVENT_ACTION_HOVER_EXIT)
        {
            pointer.Reset();
            return true;
        }
        View view(ANativeWindow_getWidth(window), ANativeWindow_getHeight(window), width, height);
        if (view.width <= 0 || view.height <= 0 || width < 1 || height < 1) return false;
        if (ignore_mouse && ((source & AINPUT_SOURCE_MOUSE) == AINPUT_SOURCE_MOUSE ||
                             source == AINPUT_SOURCE_MOUSE_RELATIVE || source == AINPUT_SOURCE_TOUCHPAD))
        {
            if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_BUTTON_RELEASE ||
                !MouseState(event, action))
                ignore_mouse = false;
            return true;
        }
        if (source == AINPUT_SOURCE_MOUSE_RELATIVE ||
            (source == AINPUT_SOURCE_TOUCHPAD && X86::Application::DinputMouseExclusive()))
            return Captured(app, event, action, source == AINPUT_SOURCE_TOUCHPAD, view);
        // Android reports indirect motion from a keyboard cover as a mouse.
        const bool mouse = (source & AINPUT_SOURCE_MOUSE) == AINPUT_SOURCE_MOUSE ||
                           (source & AINPUT_SOURCE_TOUCHPAD) == AINPUT_SOURCE_TOUCHPAD ||
                           AMotionEvent_getToolType(event, 0) == AMOTION_EVENT_TOOL_TYPE_MOUSE;
        unsigned buttons = mouse ? MouseState(event, action) : 1;
        if (mouse && (action == AMOTION_EVENT_ACTION_BUTTON_PRESS || action == AMOTION_EVENT_ACTION_BUTTON_RELEASE))
        {
            // DOWN/PRESS and RELEASE/UP describe the same physical click.
            const unsigned current = release_pending ? 0 : (press_pending ? press_pending : held);
            if (buttons == current) return true;
            if (buttons && current)
            {
                if (press_pending) press_pending = buttons;
                else Button(app, buttons);
                return true;
            }
            action = buttons ? AMOTION_EVENT_ACTION_DOWN : AMOTION_EVENT_ACTION_UP;
        }
        if (action != AMOTION_EVENT_ACTION_DOWN && action != AMOTION_EVENT_ACTION_MOVE &&
            action != AMOTION_EVENT_ACTION_UP && action != AMOTION_EVENT_ACTION_HOVER_MOVE)
            return false;
        // A cover may synthesize a plain tap without setting a button bit.
        if (action == AMOTION_EVENT_ACTION_DOWN && !buttons) buttons = 1;
        const bool exclusive = X86::Application::DinputMouseExclusive();
        int px = int(AMotionEvent_getX(event, 0)) - view.x;
        int py = int(AMotionEvent_getY(event, 0)) - view.y;
        const bool inside = px >= 0 && py >= 0 && px < view.width && py < view.height;
        if (mouse && controls.released && exclusive)
        {
            if (action == AMOTION_EVENT_ACTION_DOWN && inside)
            {
                controls.released = false;
                ignore_mouse = true;
                capture.Set(true);
            }
            return true;
        }
        if (action == AMOTION_EVENT_ACTION_DOWN)
        {
            if (!inside)
            {
                pointer.Reset();
                return true;
            }
            if (press_pending) Button(app, press_pending);
            if (held) Button(app, 0);
            press_pending = buttons;
            release_pending = false;
            steering = exclusive && !mouse;
            // Leave time for a second finger before a stationary desktop
            // hold clicks. Taps still commit on lift and drags on movement.
            const bool contact = AMotionEvent_getToolType(event, 0) == AMOTION_EVENT_TOOL_TYPE_FINGER &&
                                 !AMotionEvent_getButtonState(event);
            const int hold_ms = !contact ? 40 : (exclusive ? 150 : 300);
            next_button = std::chrono::steady_clock::now() + std::chrono::milliseconds(hold_ms);
        }
        else if (action == AMOTION_EVENT_ACTION_UP)
        {
            release_pending = held || press_pending;
            // A quick tap clicks the game's existing software pointer.
            if (press_pending && (!mouse || AMotionEvent_getToolType(event, 0) == AMOTION_EVENT_TOOL_TYPE_FINGER))
                next_button = std::chrono::steady_clock::now();
        }
        else if (!mouse && action != AMOTION_EVENT_ACTION_HOVER_MOVE && !held && !press_pending && !steering)
            return true;
        // PixelsSize describes the stretched host canvas. Games can set
        // another display resolution, as in the other window adapters.
        int gx = px * width / view.width, gy = py * height / view.height;
        int sw, sh, depth;
        User::ScreenMode(sw, sh, depth);
        GuestScreenScale::CanvasToGuest(gx, gy, sw, sh, width, height);
        Gdi::POINT at{};
        User::CursorPosition(&at);
        auto delta = pointer.Move(AInputEvent_getDeviceId(event), mouse, exclusive,
                                  action == AMOTION_EVENT_ACTION_DOWN, sw, sh, gx, gy, at.x, at.y);
        // Defer a desktop contact until it is a click or drag. The first
        // finger of a menu tap must not move the Windows cursor either.
        if (pending_position && pointer.Dragged())
        {
            pending_position = false;
            Motion(app, x - pending_x, y - pending_y);
        }
        if (press_pending && pointer.Dragged() &&
            (action == AMOTION_EVENT_ACTION_MOVE || action == AMOTION_EVENT_ACTION_UP))
        {
            const unsigned drag = press_pending;
            press_pending = 0;
            // Swipe to steer without firing. A stationary hold before
            // movement still supports a left-button drag.
            if (steering)
                release_pending = false;
            else
                Button(app, drag);
        }
        if (gx != x || gy != y || action == AMOTION_EVENT_ACTION_DOWN)
        {
            x = gx;
            y = gy;
            if (action == AMOTION_EVENT_ACTION_DOWN && !exclusive &&
                AMotionEvent_getToolType(event, 0) == AMOTION_EVENT_TOOL_TYPE_FINGER && !AMotionEvent_getButtonState(event))
            {
                pending_position = true;
                pending_x = at.x;
                pending_y = at.y;
            }
            else if (!pending_position)
                Motion(app, delta.x, delta.y);
            if (measure && action == AMOTION_EVENT_ACTION_DOWN)
                __android_log_print(ANDROID_LOG_INFO, "Neo98", "pointer from=%d,%d to=%d,%d mode=%dx%d canvas=%dx%d",
                                    at.x, at.y, x, y, sw, sh, width, height);
        }
        if (action == AMOTION_EVENT_ACTION_UP) steering = false;
        return true;
    }

#ifdef NEO98_STATE_PROBE
    std::string state_action, state_slot;
    bool replacing = false;
#endif
    std::string queued_key;
    std::chrono::steady_clock::time_point key_after{};
    std::string WriteReport(LinuxHost::Session &session)
    {
        auto report = std::make_unique<CrashReport::Report>();
        CrashFiles::Describe(*report, "manual", "android-arm64", 0, nullptr);
        session.app->CollectCrashReport(*report);
        int width, height;
        User::PixelsSize(width, height);
        char path[2048]{};
        if (!CrashFiles::Write(*report, (machine + "/Reports").c_str(), User::Pixels(),
                               width, height, path, sizeof path)) return {};
        return path;
    }

    void Chord(X86::Application &app, unsigned usage, unsigned modifier = 0)
    {
        auto key = UsbKeys::Map(usage, 0x409, true);
        if (modifier) app.KeyboardModifiers(modifier);
        app.RawKey(key.vk, 0, true, key.scan, key.extended);
        app.RawKey(key.vk, 0, false, key.scan, key.extended);
        if (modifier) app.KeyboardModifiers(0);
    }

    void Adapter(LinuxHost::Session &session)
    {
        auto &net = session.network;
        if (controls.boot == 2 || !net.Online())
        {
            controls.Notify(activity, "adapter", controls.boot == 2 ? "Safe mode" : "Disconnected");
            return;
        }
        NetHost::Interface list[16];
        const unsigned count = net.Interfaces(list, 16);
        unsigned address = 0;
        for (unsigned i = 0; i < count; ++i)
        {
            if (list[i].loopback || !list[i].address) continue;
            if (!address || list[i].gateway) address = list[i].address;
            if (list[i].gateway) break;
        }
        char label[32];
        snprintf(label, sizeof label, "%u.%u.%u.%u", address >> 24, (address >> 16) & 255,
                 (address >> 8) & 255, address & 255);
        controls.Notify(activity, "adapter", address ? label : "No IPv4 address");
    }

    void Command(LinuxHost::Session &session, AndroidMachine::Media &media, const AndroidMachine::Message &event)
    {
        const auto &action = event.action;
        if (action == "open")
        {
            OpenMenu(*session.app);
            Adapter(session);
        }
        else if (action == "focus") focused = event.value;
        else if (action == "auto") controls.auto_pause = event.value;
        else if (action == "shortcut") controls.shortcut = event.value;
        else if (action == "close") controls.menu = false;
        else if (action == "pause" || action == "resume")
        {
            controls.manual = action == "pause";
            controls.menu = false;
        }
        else if (!controls.menu) return;
#ifdef NEO98_STATE_PROBE
        else if (action == "saveState" || action == "loadState")
        {
            state_action = action;
            state_slot = event.text;
            replacing = event.value;
            controls.menu = controls.manual = false;
        }
#endif
        else if (action == "online")
        {
            session.network.SetOnline(event.value);
            Adapter(session);
        }
        else if (action == "wifi")
        {
            controls.wifi = event.value;
            controls.wireless.Enable(event.value);
            if (event.value) controls.Notify(activity, "wifiScan");
        }
        else if (action == "lan")
            session.network.SetListen(event.value ? "any" : "127.0.0.1");
        else if (action == "fps")
        {
            controls.fps = event.value;
            // Publish a clean picture on resume even on a static desktop.
            // The common resume path resets the sample and overlay.
            redraw = true;
        }
        else if (action == "report")
        {
            auto path = WriteReport(session);
            if (path.empty()) controls.Notify(activity, "error", "Could not write the report. Check Documents and free space.");
            else controls.Notify(activity, "report", path);
        }
        else if (action == "drive" || action == "disc")
        {
            const bool drive = action == "drive";
            auto path = drive && event.text.empty() ? machine + "/D" : event.text;
            auto issue = media.Swap(session, drive ? 'D' : 'E', path, event.value);
            if (issue.empty()) controls.Notify(activity, action.c_str(), event.text, event.value);
            else controls.Notify(activity, "error", issue);
        }
        else if (action == "boot")
        {
            reboot = event.value ? 2 : 1;
        }
        else
        {
            controls.menu = controls.manual = false;
            if (action == "release") controls.released = true;
            // Deliver only after the overlay closes and the machine clock resumes.
            if (action == "delete" || action == "closeApp" || action == "shutdown") queued_key = action;
        }
        if (measure) __android_log_print(ANDROID_LOG_INFO, "Neo98", "machine %s flag=%d", action.c_str(), event.value);
    }

    void MenuKey(X86::Application &app)
    {
        if (queued_key.empty() || (key_after != std::chrono::steady_clock::time_point{} &&
                                  std::chrono::steady_clock::now() < key_after)) return;
        if (queued_key == "delete") X86::Application::RequestCtrlAltDelete();
        else if (queued_key == "closeApp") Chord(app, 61, 4); // Alt+F4
        else if (queued_key == "shutdown")
        {
            // Ask the real Windows shell to present its own shutdown dialog.
            if (!User::FindWindowEx(0, 0, "Shell_TrayWnd", nullptr))
            {
                X86::Application::RequestCtrlAltDelete();
                controls.Notify(activity, "notice", "Choose Shut Down in the Windows security dialog.");
            }
            else
            {
                Chord(app, 41, 1); // Ctrl+Esc: Start
                queued_key = "lastItem";
                key_after = std::chrono::steady_clock::now() + std::chrono::milliseconds(320);
                return;
            }
        }
        else if (queued_key == "lastItem")
        {
            Chord(app, 82); // Up to Shut Down.
            queued_key = "accept";
            key_after = std::chrono::steady_clock::now() + std::chrono::milliseconds(130);
            return;
        }
        else if (queued_key == "accept") Chord(app, 40);
        queued_key.clear();
        key_after = {};
    }

    void Run()
    {
#ifdef NEO98_DX_PROBE
        DxProbe::Session probe(measure);
#endif
        std::string drive = machine + "/C";
        char binary[] = "android", option[] = "--drive-c";
        std::string internal = machine + "/D", mapping = "D=" + internal;
        AndroidMachine::Media media;
        media.internal = media.folder = internal;
        char mount[] = "--drive";
#ifdef NEO98_STATE_PROBE
        // Explicit diagnostic build. Never point a restore at the ordinary
        // writable installation. Both backing directories are read-only.
        const std::string lab = folder + "/state-lab";
        std::string operation;
        std::ifstream(lab + "/request") >> operation;
        HostSettings::Settings settings;
        std::string layout;
        char reason[256]{};
        if ((operation != "save" && operation != "load" && operation != "manual") ||
            !HostGameMachine::LoadSettings(lab, settings) || settings.game_source != machine ||
            settings.game_program != program || settings.drives[3] != internal ||
            !HostSaveState::ReadFile(lab + "/runtime.layout", layout) ||
            !MachineState::SetLayout(layout.data(), layout.size(), reason, sizeof reason))
        {
            __android_log_print(ANDROID_LOG_ERROR, "Neo98", "state probe setup refused %s", reason);
            ANativeActivity_finish(activity);
            return;
        }
        // Compare translator limits across process restarts with one diagnostic APK.
        std::ifstream cap(lab + "/fex-maxinst");
        if (cap)
        {
            std::string value;
            std::getline(cap, value);
            if ((value != "32" && value != "64" && value != "128" && value != "192" &&
                 value != "300" && value != "600") || setenv("NEO98_FEX_MAXINST", value.c_str(), 1))
            {
                __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Invalid FEX lab limit");
                ANativeActivity_finish(activity);
                return;
            }
        }
        // Private sessions start on the layered D: and an empty E:.
        // Leave the normal installation's remembered media alone.
        controls.drive.clear();
        controls.disc.clear();
        LinuxHost::States states(lab);
        AndroidMachine::StateSlots slots;
        auto publish_slots = [&] {
            slots.Refresh(states.Entries());
            controls.Notify(activity, "stateLab", slots.Times());
        };
        states.notify = [&](const std::string &title, const std::string &message, bool failed) {
            if (failed) return controls.Notify(activity, "notice", title + " " + message);
            std::string notice = "Machine state saved · " + message;
            if (!slots.RetirePrevious(lab, message)) notice += " · Previous copy retained";
            controls.Notify(activity, "notice", notice);
        };
        const bool loading = (controls.boot == 0 && operation == "load") || controls.boot == 3;
        // Pass the exact selection across process death. The automatic
        // backup made before restarting changes the store's current ID.
        const auto restore = !loading ? std::string{} :
                             controls.restore_id.empty() ? states.Last() : controls.restore_id;
        if (loading && restore.empty())
        {
            __android_log_print(ANDROID_LOG_ERROR, "Neo98", "state probe has no usable state");
            ANativeActivity_finish(activity);
            return;
        }
        char tree[] = "--system-tree", below[] = "--drive-below";
        std::string upper = HostGameMachine::Layer(lab);
        std::string extra = "D=" + HostGameMachine::DriveLayer(lab, 'D');
        char *args[] = {binary, tree, drive.data(), option, upper.data(), mount, extra.data(), below, mapping.data(), nullptr};
#else
        char *args[] = {binary, option, drive.data(), mount, mapping.data(), nullptr};
#endif
        LinuxHost::Options options;
        if (!desktop.empty() && controls.boot != 2)
        {
            // Use the shared host's session-only desktop and display mode list.
            char size[] = "--desktop";
            char *display[] = {binary, size, desktop.data(), nullptr};
            if (!LinuxHost::Parse(3, display, options))
            {
                __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Invalid guest desktop size");
                ANativeActivity_finish(activity);
                return;
            }
        }
        // Validate the configured machine first, even for a direct launch.
        if (controls.boot == 1 || controls.boot == 2) program = "desktop";
        if (program != "desktop")
        {
            options.exe = program;
            if (!arguments.empty()) options.command = "\"" + program + "\" " + arguments;
            options.directory = program.substr(0, program.find_last_of('\\') + 1);
        }
        // Android's shared Documents volume can return ENOSYS for flock.
        // Each profile owns one public installation and one private lock.
        if (machine != folder + "/machine") options.lock_base = folder + "/documents-C";
        options.safe_mode = controls.boot == 2;
        options.offline = !controls.online;
        options.net_listen = controls.lan ? "any" : "127.0.0.1";
        options.printer = folder + "/printer";
        options.reports = folder + "/reports";
        AndroidAudio audio;
        auto &wireless = controls.wireless;
        if (!options.safe_mode) HostDevices::current = &wireless;
        // A restart creates a new process. Select code generation before
        // constructing any FEX context, including a save-state restore.
        if ((!controls.shared_exits && setenv("NEO98_FEX_INLINE_BUDGET", "1", 1)) ||
            (controls.short_blocks && setenv("NEO98_FEX_MAXINST", "64", 1)))
        {
            __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Cannot configure FEX");
            ANativeActivity_finish(activity);
            return;
        }
        LinuxHost::Session session(int(std::size(args)) - 1, args, options);
        std::string cache = controls.cache_dir;
        if (!cache.empty()) cache += "/neo98-vulkan.bin";
#ifdef NEO98_STATE_PROBE
        if (std::ifstream(lab + "/cold-pipelines")) cache.clear();
#endif
        auto *gpu = HostVulkan::InstallConfigured(cache.c_str(), measure, controls.video);
        auto save_cache = [&] {
            auto bytes = HostVulkan::SavePipelineCache();
            if (measure) __android_log_print(ANDROID_LOG_INFO, "Neo98", "pipeline saved=%llu", bytes);
        };
        X86::Application::SetGpuBackend(gpu);
        X86::Application::SetRefreshRate(refresh);
        auto blocks = GuestTranslations();
        // A successful ExitWindowsEx returns control to the platform host.
        struct SessionEnd
        {
            bool requested = false;
            unsigned flags = 0;
            static void End(void *opaque, X86::Application &, unsigned flags, unsigned code)
            {
                static_cast<SessionEnd *>(opaque)->requested = true;
                static_cast<SessionEnd *>(opaque)->flags = flags;
                __android_log_print(ANDROID_LOG_INFO, "Neo98", "session ended flags=%x code=%u", flags, code);
            }
            SessionEnd() { X86::Application::SetSessionEndHook(this, End); }
            ~SessionEnd() { X86::Application::SetSessionEndHook(nullptr, nullptr); }
        } end;
        auto diagnostics = [this](X86::Application &guest, const unsigned short *) {
            if (measure)
                guest.log = [](const char *line) {
                    if (!strncmp(line, "DOSVM machine up ", 17) || !strncmp(line, "DOSVM first frame ", 18) ||
                        !strncmp(line, "DOSVM stopped ", 14) || !strncmp(line, "DOSVM finished ", 15) ||
                        !strncmp(line, "OutputDebugString ", 18) || strstr(line, "binding failed") ||
                        !strncmp(line, "MISSING ", 8) || !strncmp(line, "DLL dependency load failed", 26))
                        __android_log_print(ANDROID_LOG_INFO, "Neo98", "%.600s", line);
                };
            return 0;
        };
#ifdef NEO98_STATE_PROBE
        if (!session.Start(false, [&] { return states.Prepare(restore); },
                           [&](X86::Application &guest, const unsigned short *clock) {
                               diagnostics(guest, clock);
                               int result = states.BeforeStart(guest, clock);
                               return !restore.empty() && !states.Rebuilt() ? -1 : result;
                           }))
#else
        if (!session.Start(false, {}, diagnostics))
#endif
        {
            __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Guest start failed: %s",
                                session.app ? session.app->Error() : "mount or machine data");
            ANativeActivity_finish(activity);
            return;
        }
        auto &app = *session.app;
#ifdef NEO98_STATE_PROBE
        states.Attach(app, [](bool value, const char *) { X86::Application::PauseMachine(value); },
                      [&](const std::string &id) {
                          if (!id.empty())
                          {
                              controls.restore_id = id;
                              reboot = 3;
                          }
                          end.requested = true;
                      });
        publish_slots();
        if (states.Rebuilt()) controls.Notify(activity, "notice", "Machine state loaded");
        bool requested = false;
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "state probe rebuilt=%d", states.Rebuilt());
#endif
        if (!controls.drive.empty())
        {
            auto error = media.Swap(session, 'D', controls.drive, controls.readonly, false);
            if (!error.empty()) controls.Notify(activity, "missingD", error);
        }
        if (controls.disc.empty() || !media.Swap(session, 'E', controls.disc, true, false).empty())
        {
            media.Swap(session, 'E', "", true, false);
            if (!controls.disc.empty()) controls.Notify(activity, "missingE");
        }
        if (measure)
        {
            int width, height, depth;
            User::DesktopMode(width, height, depth);
            __android_log_print(ANDROID_LOG_INFO, "Neo98", "desktop=%dx%dx%d", width, height, depth);
            __android_log_print(ANDROID_LOG_INFO, "Neo98", "gpu=%s refresh=%u",
                                gpu ? gpu->Name() : "none", refresh);
        }
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "guest started mode=%s cpu=%s",
                            program == "desktop" ? "desktop" : "direct",
                            app.cpu && app.cpu->Backend() == X86::CpuBackend::Fex ? "FEX" : "other");
        unsigned frames = 0;
        unsigned previous_presents = X86::Application::SessionHalPresents();
        std::optional<AndroidFrames::Rates> rates;
        bool first_sample = false;
#ifdef NEO98_TIMINGS
        auto last_compiles = GuestTranslations(), last_compile_ns = GuestCompileNs();
#endif
        auto sample = std::chrono::steady_clock::now();
        auto report = [&] {
            const auto now = std::chrono::steady_clock::now();
            const long elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - sample).count();
            const unsigned presents = X86::Application::SessionHalPresents();
            if (controls.fps)
            {
                first_sample = !rates;
                rates = AndroidFrames::Rates{AndroidFrames::PerSecond(frames, elapsed),
                                             AndroidFrames::PerSecond(presents - previous_presents, elapsed)};
            }
            previous_presents = presents;
            sample = now;
            const unsigned posted = frames;
            frames = 0;
            if (!measure) return;
#ifdef NEO98_TIMINGS
#ifdef NEO98_DX_PROBE
            probe.Report();
            __android_log_print(ANDROID_LOG_INFO, "Neo98", "dxcache clears=%llu", GuestCacheClears());
#endif
            // Guest callbacks may re-enter ExecuteThread and outlive a sample.
            // Account for each translation exactly once, when it completes.
            const auto compiles = GuestTranslations(), compile_ns = GuestCompileNs();
            __android_log_print(ANDROID_LOG_INFO, "Neo98", "stage compile n=%llu ns=%llu",
                                compiles - last_compiles, compile_ns - last_compile_ns);
            last_compiles = compiles;
            last_compile_ns = compile_ns;
            AndroidProfile::Report();
            __android_log_print(ANDROID_LOG_INFO, "Neo98", "cpu calls=%u", app.ApiCalls());
#endif
            audio.Report();
            unsigned boxes = 0;
            const unsigned queued = HostDosVm::AudioQueued(&boxes);
            if (boxes)
                __android_log_print(ANDROID_LOG_INFO, "Neo98", "DOSBox Pure interpreter sessions=%u queued=%u",
                                    boxes, queued);
#ifdef NEO98_STATE_PROBE
            __android_log_print(ANDROID_LOG_INFO, "Neo98",
                                "fex totals compile_ns=%llu clears=%llu invalidations=%llu drops=%llu",
                                GuestCompileNs(), GuestCacheClears(), AndroidFex::invalidations, AndroidFex::drops);
#endif
            auto pipelines = HostVulkan::PipelineCounters();
            __android_log_print(ANDROID_LOG_INFO, "Neo98",
                                "pipeline loaded=%llu created=%llu valid=%llu hits=%llu create_ns=%llu load_ns=%llu",
                                pipelines.loaded, pipelines.created, pipelines.valid, pipelines.hits,
                                pipelines.create_ns, pipelines.load_ns);
            auto stats = HostVulkan::Counters();
            int width, height, depth;
            User::ScreenMode(width, height, depth);
            __android_log_print(ANDROID_LOG_INFO, "Neo98",
                                "sample ms=%ld displayed=%u frames=%u draws=%llu merged=%llu submits=%llu readbacks=%llu jit=%llu mode=%dx%dx%d",
                                elapsed, posted, presents, stats.draws, HostVulkan::MergedDraws(), stats.submissions, stats.readbacks,
                                GuestTranslations() - blocks, width, height, depth);
        };
        unsigned serial = 0;
        unsigned published_present = previous_presents;
        bool expect_present = false;
        auto next = std::chrono::steady_clock::now();
        bool paused = false;
        while (!stop && !end.requested && !session.Finished())
        {
            unsigned flags, code;
            if (app.Status() == X86::Application::Exited && X86::Application::SessionCommitted(flags, code))
                break;
            bool active;
            {
                std::lock_guard lock(guard);
                for (auto &event : controls.Drain()) Command(session, media, event);
                if (reboot) break;
                const bool visible = resumed && window;
                const bool accepts = visible && focused && !controls.manual && !controls.menu;
                active = visible && (focused || !controls.auto_pause) && !controls.manual && !controls.menu;
                if (!accepts || !queue)
                {
                    if (modifiers) app.KeyboardModifiers(0);
                    modifiers = 0;
                    for (unsigned usage = 0; usage < std::size(held_keys); ++usage)
                        if (held_keys[usage])
                        {
                            auto key = UsbKeys::Map(usage, 0x409, true);
                            app.RawKey(key.vk, 0, false, key.scan, key.extended);
                            held_keys[usage] = false;
                        }
                    ReleasePointer(app);
                    ignore_mouse = false;
                    if (!controls.manual || controls.menu || !visible) multi_touch = secondary.possible = false;
                }
                if (!accepts) capture.Set(false);
                // Even a frozen session must drain Android's queue. In
                // particular the menu shortcut must not leak on resume.
                if (visible && queue && !accepts)
                {
                    AInputEvent *event;
                    while (AInputQueue_getEvent(queue, &event) >= 0)
                    {
                        if (AInputQueue_preDispatchEvent(queue, event)) continue;
                        if (controls.manual && !controls.menu && AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION)
                        {
                            int action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
                            Gesture(app, event, action);
                        }
                        AInputQueue_finishEvent(queue, event, true);
                    }
                }
                if (active)
                {
                    if (paused)
                    {
                        sample = std::chrono::steady_clock::now();
                        previous_presents = X86::Application::SessionHalPresents();
                        frames = 0;
                        rates.reset();
                        first_sample = false;
                        presenter->displayed = 0;
                    }
                    int width, height;
                    User::PixelsSize(width, height);
                    AInputEvent *event;
                    while (accepts && queue && AInputQueue_getEvent(queue, &event) >= 0)
                    {
                        if (AInputQueue_preDispatchEvent(queue, event)) continue;
#ifdef NEO98_TIMINGS
                        AndroidProfile::Scope timingInput(AndroidProfile::input);
#endif
                        bool handled = Input(app, event, width, height);
                        AInputQueue_finishEvent(queue, event, handled);
                        if (controls.menu) { active = false; break; }
                    }
                    if (active) TickButton(app);
                    // Align one host poll with the next exclusive DirectDraw
                    // update. A 16 ms poll can sample scanout just before a
                    // paced flip, then miss that flip during the next Pump.
                    // Allow half an interval of jitter either way. Always
                    // fall back to periodic sampling for direct primary writes.
                    constexpr auto interval = std::chrono::milliseconds(16);
                    const auto now = std::chrono::steady_clock::now();
                    const bool changed = published_present != X86::Application::SessionHalPresents();
                    const bool ready = controls.align_polls && changed && serial != User::FrameSerial() && User::ExclusiveMode();
                    const bool defer = controls.align_polls && expect_present && !ready && !redraw && User::ExclusiveMode() &&
                                       now < next + interval / 2;
#ifdef NEO98_TIMINGS
                    if ((defer && now >= next) || (ready && now < next && now >= next - interval / 2))
                        AndroidProfile::paths.polls = true;
#endif
                    if ((now >= next && !defer) || (ready && now >= next - interval / 2))
                    {
                        next = now + interval;
                        expect_present = false;
                        const bool exclusive = X86::Application::DinputMouseExclusive();
                        if (!exclusive) controls.released = false;
                        capture.Set(active && focused && !controls.released && exclusive);
                        if (HostDevices::current && (HostDevices::captures[0].window || HostDevices::captures[1].window))
                        {
                            AH_Status status{};
                            HostDevices::current->Status(status);
                            HostDevices::CaptureInput(status);
                        }
#ifdef NEO98_TIMINGS
                        const auto renderStart = AndroidProfile::Clock::now();
#endif
                        bool dirty = User::Render();
#ifdef NEO98_TIMINGS
                        AndroidProfile::render.Record((AndroidProfile::Clock::now() - renderStart).count());
#endif
                        User::PixelsSize(width, height);
                        frames += presenter->displayed.exchange(0);
                        if (dirty || redraw || first_sample || presenter->retry.exchange(false) || serial != User::FrameSerial())
                        {
                            serial = User::FrameSerial();
                            expect_present = ready;
                            published_present = X86::Application::SessionHalPresents();
                            const bool desktop_mode = !User::ScreenModeActive() && !User::ExclusiveMode();
#ifdef NEO98_TIMINGS
                            presenter->latest = published_present;
#endif
                            presenter->Publish(User::Pixels(), width, height, desktop_mode, rates);
                            redraw = first_sample = false;
                        }
                    }
                }
            }
            if (paused == active)
            {
                paused = !active;
                X86::Application::PauseMachine(paused);
                HostDosVm::Pause(paused);
                if (paused) save_cache();
                if (measure) __android_log_print(ANDROID_LOG_INFO, "Neo98", "machine paused=%d", paused);
            }
            audio.Active(active);
            if (active)
            {
                MenuKey(app);
                // As on the Mac, wait for Explorer's taskbar before starting
                // the installed hardware utility. A plain game has no tray.
                if (controls.wifi && !options.safe_mode && !wireless.started && !wireless.missing &&
                    int(X86::Application::TickCount() - wireless.next_check) >= 0)
                {
                    wireless.next_check = X86::Application::TickCount() + 1000;
                    if (User::FindWindowEx(0, 0, "Shell_TrayWnd", nullptr))
                    {
                        constexpr const char *path = "C:\\WINDOWS\\NEO98HW.EXE";
                        unsigned node;
                        if (!Files::System().Lookup(path, node))
                        {
                            if (!User::FindWindowEx(0, 0, "NEO98Hardware", nullptr))
                                X86::Application::RequestOpen(path);
                            if (measure) __android_log_print(ANDROID_LOG_INFO, "Neo98", "wireless tray requested");
                            wireless.started = true;
                        }
                        else
                        {
                            wireless.missing = true;
                            controls.Notify(activity, "notice", "Wi-Fi needs the Windows hardware utility. Update your Mac installation.");
                        }
                    }
                }
#ifdef NEO98_TIMINGS
                const auto pumpStart = AndroidProfile::Clock::now();
#endif
#ifdef NEO98_STATE_PROBE
                if (!state_action.empty())
                {
                    const auto index = slots.Index(state_slot);
                    if (!media.SnapshotReady())
                        controls.Notify(activity, "notice", "Return to Internal D: and eject E: before using states.");
                    else if (states.NeedsRun() || app.DosVmProcess() || index == slots.Count)
                        controls.Notify(activity, "notice", "Wait for a running Windows session.");
                    else
                    {
                        const auto &entry = slots.entries[index];
                        if (state_action == "saveState")
                        {
                            if (entry.id.empty() || replacing) states.Save(state_slot);
                            else controls.Notify(activity, "notice", "Slot occupied. Reopen Save states.");
                        }
                        else if (entry.usable && !entry.id.empty())
                            states.Save("", entry.id); // Back up before restarting.
                        else controls.Notify(activity, "notice", "No usable machine state.");
                    }
                    state_action.clear();
                }
#endif
                app.Pump(8);
#ifdef NEO98_STATE_PROBE
                if (!requested && operation == "save" && media.SnapshotReady() && X86::Application::SessionHalPresents() >= 90)
                {
                    requested = true;
                    states.Save("Replay");
                }
                const bool pending = states.NeedsRun();
                states.Poll();
                if (pending && !states.NeedsRun() && !end.requested)
                    publish_slots();
#endif
#ifdef NEO98_TIMINGS
                AndroidProfile::pump.Record((AndroidProfile::Clock::now() - pumpStart).count());
#endif
                // DeviceIoControl can run on a translated Windows thread.
                // Only enter the Java VM once back on the Android host stack.
                if (auto request = wireless.requested.exchange(0); request && controls.wifi)
                {
                    if (measure) __android_log_print(ANDROID_LOG_INFO, "Neo98", "wireless request=%u", request);
                    controls.Notify(activity, request == AH_SCAN ? "wifiScan" : "wifiSettings");
                }
                if ((measure || controls.fps) && std::chrono::steady_clock::now() - sample >= std::chrono::seconds(1))
                    report();
                // Explorer may be parked in GetMessage while a child is
                // rendering. Only yield when the whole machine is quiet.
                if (app.WaitingForInput())
                {
                    const unsigned delay = controls.idle_deadlines ? app.IdleMicroseconds(2000)
                                                                   : (app.SystemRunnable() ? 0 : 2000);
#ifdef NEO98_TIMINGS
                    if (controls.idle_deadlines) AndroidProfile::paths.deadlines = true;
#endif
                    if (delay)
                        std::this_thread::sleep_for(std::chrono::microseconds(delay));
                }
            }
            else
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        capture.Set(false);
        if (paused)
        {
            X86::Application::PauseMachine(false);
            HostDosVm::Pause(false);
        }
        if (measure) report();
        save_cache();
        Registry::Flush();
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "guest stop status=%u calls=%u windows=%u error=%s",
                            app.Status(), app.ApiCalls(), User::LiveWindows(), app.Error());
        if (end.requested && (end.flags & 2)) reboot = 1;
        if (!stop && !reboot) ANativeActivity_finish(activity);
    }
};

Guest &State(ANativeActivity *activity) { return *static_cast<Guest *>(activity->instance); }

template<class Function> void Update(ANativeActivity *activity, Function change)
{
    auto &guest = State(activity);
    std::lock_guard lock(guest.guard);
    change(guest);
}
}

bool StartGuest(ANativeActivity *activity)
{
    std::string folder = activity->internalDataPath;
#ifdef NEO98_STATE_PROBE
    std::ifstream file(folder + "/state-lab/launch");
    if (!file)
    {
        __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Missing private state-lab/launch");
        ANativeActivity_finish(activity);
        return true;
    }
#else
    std::ifstream file(folder + "/launch");
#endif
    if (!file) return false;
    std::string path, arguments, rate, trace, desktop, overlay;
    std::getline(file, path);
    std::getline(file, arguments);
    std::getline(file, rate);
    std::getline(file, trace);
    std::getline(file, desktop);
    std::getline(file, overlay);
    unsigned refresh = HostRefresh::Usual;
    if ((!overlay.empty() && overlay != "fps") || (!trace.empty() && trace != "measure") ||
        path.size() >= 260 || (path != "desktop" && path.rfind("C:\\", 0)) ||
        arguments.size() > 1024 || (!rate.empty() && (!HostRefresh::Parse(rate.c_str(), refresh) || !refresh)))
    {
        __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Invalid debug launch file");
        ANativeActivity_finish(activity);
        return true;
    }
    // Only the setup activity writes this private location after validating
    // both parts of the installation. Legacy debug probes retain their drive.
    std::string machine = folder + "/machine";
    std::ifstream location(folder + "/machine.path");
    if (location) std::getline(location, machine);
    struct stat status{};
    if (machine.empty() || stat((machine + "/C").c_str(), &status) || !S_ISDIR(status.st_mode) ||
        stat((machine + "/C.registry").c_str(), &status) || !S_ISREG(status.st_mode))
    {
        __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Missing drive or registry journal");
        ANativeActivity_finish(activity);
        return true;
    }
    // Debug fixtures can start the native component without SetupActivity.
    const std::string internal = machine + "/D";
    if ((mkdir(internal.c_str(), 0755) && errno != EEXIST) ||
        stat(internal.c_str(), &status) || !S_ISDIR(status.st_mode))
    {
        __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Cannot prepare internal D drive");
        ANativeActivity_finish(activity);
        return true;
    }
    auto *guest = new Guest(activity);
    guest->folder = folder;
    guest->machine = machine;
    guest->program = path;
    guest->arguments = arguments;
    guest->refresh = refresh;
    guest->measure = trace == "measure";
    if (!guest->controls.Bind(activity, overlay == "fps", desktop == "1280x1024"))
    {
        __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Cannot bind machine controls");
        delete guest;
        ANativeActivity_finish(activity);
        return true;
    }
    // The launcher can supply the initial setting. A saved choice wins
    // for the menu's 1280 mode. Other developer resolutions stay explicit.
    if (desktop.empty() || desktop == "1280x1024")
        desktop = guest->controls.high_resolution ? "1280x1024" : "";
    guest->desktop = desktop;
    activity->instance = guest;
    auto callbacks = activity->callbacks;
    callbacks->onNativeWindowCreated = [](ANativeActivity *a, ANativeWindow *w) {
        ANativeWindow_setBuffersGeometry(w, 0, 0, WINDOW_FORMAT_RGBA_8888);
        Update(a, [&](Guest &state) {
            state.presenter = std::make_unique<Presenter>(w, state.controls.fast_scale);
            state.window = w;
            state.redraw = true;
        });
    };
    callbacks->onNativeWindowDestroyed = [](ANativeActivity *a, ANativeWindow *) {
        Update(a, [](Guest &state) {
            state.presenter.reset();
            state.window = nullptr;
        });
    };
    callbacks->onNativeWindowRedrawNeeded = [](ANativeActivity *a, ANativeWindow *) {
        Update(a, [](Guest &state) { state.redraw = true; });
    };
    callbacks->onInputQueueCreated = [](ANativeActivity *a, AInputQueue *q) {
        Update(a, [&](Guest &state) { state.queue = q; });
    };
    callbacks->onInputQueueDestroyed = [](ANativeActivity *a, AInputQueue *) {
        Update(a, [](Guest &state) { state.queue = nullptr; });
    };
    callbacks->onWindowFocusChanged = [](ANativeActivity *a, int focused) {
        if (focused) Immersive(a);
        auto &capture = State(a).capture;
        capture.focused = focused;
        capture.Apply();
    };
    callbacks->onResume = [](ANativeActivity *a) {
        ANativeActivity_setWindowFlags(a, AWINDOW_FLAG_KEEP_SCREEN_ON, 0);
        Update(a, [](Guest &state) { state.resumed = true; state.redraw = true; });
    };
    callbacks->onPause = [](ANativeActivity *a) {
        ANativeActivity_setWindowFlags(a, 0, AWINDOW_FLAG_KEEP_SCREEN_ON);
        Update(a, [](Guest &state) { state.resumed = false; });
    };
    callbacks->onDestroy = [](ANativeActivity *a) {
        auto &state = State(a);
        state.stop = true;
        state.worker.join();
        delete &state;
        a->instance = nullptr;
    };
    guest->worker = std::thread([guest] {
        guest->Run();
        // Flush and release the old session and volume lock before boot.
        if (!guest->stop && guest->reboot)
            guest->controls.Notify(guest->activity, "restart", guest->reboot == 3 ? guest->controls.restore_id : "", guest->reboot == 2);
    });
    return true;
}
