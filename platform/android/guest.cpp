// SPDX-License-Identifier: GPL-2.0-or-later
// Native host services use the same runtime access as the Linux window adapter.
#define private public
#include "../../src/x86_app.h"
#undef private
#include "../../src/usb_keys.h"
#include "../../tools/linux_session.h"
#include "../../tools/guest_screen_scale.h"
#include "../../tools/host_vulkan.h"
#include <android/log.h>
#include <android/native_activity.h>
#include <android/keycodes.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <mutex>
#include <thread>
#include <sys/stat.h>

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
bool Paint(ANativeWindow *window, const unsigned char *bits, int width, int height)
{
    ANativeWindow_Buffer out{};
    if (!bits || width < 1 || height < 1 || ANativeWindow_lock(window, &out, nullptr))
        return false;
    View view(out.width, out.height, width, height);
    for (int y = 0; y < out.height; ++y)
    {
        auto row = static_cast<uint32_t *>(out.bits) + y * out.stride;
        std::fill_n(row, out.width, 0xff000000u);
        if (y < view.y || y >= view.y + view.height)
            continue;
        auto src = bits + size_t((y - view.y) * height / view.height) * width * 4;
        for (int x = 0; x < view.width; ++x)
        {
            const auto *p = src + x * width / view.width * 4;
            row[view.x + x] = 0xff000000u | unsigned(p[0]) << 16 | unsigned(p[1]) << 8 | p[2];
        }
    }
    return ANativeWindow_unlockAndPost(window) == 0;
}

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

struct Guest
{
    ANativeActivity *activity;
    std::string folder, program;
    std::mutex guard;
    ANativeWindow *window = nullptr;
    AInputQueue *queue = nullptr;
    bool resumed = false, redraw = true, held = false;
    int x = 0, y = 0;
    unsigned modifiers = 0;
    bool held_keys[224] = {};
    std::atomic<bool> stop{false};
    std::thread worker;

    bool Input(X86::Application &app, AInputEvent *event, int width, int height)
    {
        if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY)
        {
            bool down = AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_DOWN;
            unsigned usage = Usage(AKeyEvent_getKeyCode(event));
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
        if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL)
            held = false;
        else if (action != AMOTION_EVENT_ACTION_DOWN && action != AMOTION_EVENT_ACTION_MOVE)
            return false;
        View view(ANativeWindow_getWidth(window), ANativeWindow_getHeight(window), width, height);
        if (!view.width || !view.height || width < 1 || height < 1) return false;
        int px = int(AMotionEvent_getX(event, 0)) - view.x;
        int py = int(AMotionEvent_getY(event, 0)) - view.y;
        if (action == AMOTION_EVENT_ACTION_DOWN)
            held = px >= 0 && py >= 0 && px < view.width && py < view.height;
        x = std::clamp(px * width / view.width, 0, width - 1);
        y = std::clamp(py * height / view.height, 0, height - 1);
        app.MouseButtons(x, y, held ? 1 : 0);
        return true;
    }

    void Run()
    {
        std::string drive = folder + "/machine/C";
        char binary[] = "android", option[] = "--drive-c";
        char *args[] = {binary, option, drive.data(), nullptr};
        LinuxHost::Options options;
        if (program != "desktop")
        {
            options.exe = program;
            options.directory = program.substr(0, program.find_last_of('\\') + 1);
        }
        options.offline = true;
        options.printer = folder + "/printer";
        options.reports = folder + "/reports";
        LinuxHost::Session session(3, args, options);
        X86::Application::SetGpuBackend(HostVulkan::Install());
        // A successful ExitWindowsEx returns control to the platform host.
        struct SessionEnd
        {
            bool requested = false;
            static void End(void *opaque, X86::Application &, unsigned flags, unsigned code)
            {
                static_cast<SessionEnd *>(opaque)->requested = true;
                __android_log_print(ANDROID_LOG_INFO, "Neo98", "session ended flags=%x code=%u", flags, code);
            }
            SessionEnd() { X86::Application::SetSessionEndHook(this, End); }
            ~SessionEnd() { X86::Application::SetSessionEndHook(nullptr, nullptr); }
        } end;
        if (!session.Start())
        {
            __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Guest start failed: %s",
                                session.app ? session.app->Error() : "mount or machine data");
            ANativeActivity_finish(activity);
            return;
        }
        auto &app = *session.app;
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "guest started mode=%s cpu=%s",
                            program == "desktop" ? "desktop" : "direct",
                            app.cpu && app.cpu->Backend() == X86::CpuBackend::Fex ? "FEX" : "other");
        unsigned serial = 0;
        auto next = std::chrono::steady_clock::now();
        while (!stop && !end.requested && !session.Finished())
        {
            unsigned flags, code;
            if (app.Status() == X86::Application::Exited && X86::Application::SessionCommitted(flags, code))
                break;
            bool active;
            {
                std::lock_guard lock(guard);
                active = resumed && window;
                if (!active || !queue)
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
                }
                if ((!active || !queue) && held)
                {
                    app.MouseButtons(x, y, 0);
                    held = false;
                }
                if (active)
                {
                    int width, height;
                    User::PixelsSize(width, height);
                    AInputEvent *event;
                    while (queue && AInputQueue_getEvent(queue, &event) >= 0)
                    {
                        if (AInputQueue_preDispatchEvent(queue, event)) continue;
                        bool handled = Input(app, event, width, height);
                        AInputQueue_finishEvent(queue, event, handled);
                    }
                    if (std::chrono::steady_clock::now() >= next)
                    {
                        next = std::chrono::steady_clock::now() + std::chrono::milliseconds(16);
                        bool dirty = User::Render();
                        User::PixelsSize(width, height);
                        if (dirty || redraw || serial != User::FrameSerial())
                        {
                            serial = User::FrameSerial();
                            redraw = !Paint(window, User::Pixels(), width, height);
                        }
                    }
                }
            }
            if (active)
            {
                app.Pump(8);
                if (app.WaitingForInput())
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            else
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        Registry::Flush();
        __android_log_print(ANDROID_LOG_INFO, "Neo98", "guest stop status=%u calls=%u windows=%u error=%s",
                            app.Status(), app.ApiCalls(), User::LiveWindows(), app.Error());
        if (!stop) ANativeActivity_finish(activity);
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
    FILE *file = fopen((folder + "/launch").c_str(), "r");
    if (!file) return false;
    char path[260] = {};
    auto line = fgets(path, sizeof path, file);
    const bool complete = line && (feof(file) || fgetc(file) == EOF) && !ferror(file);
    fclose(file);
    path[strcspn(path, "\r\n")] = 0;
    if (!complete || (strcmp(path, "desktop") && strncmp(path, "C:\\", 3)))
    {
        __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Expected desktop or an absolute guest path");
        ANativeActivity_finish(activity);
        return true;
    }
    struct stat status{};
    if (stat((folder + "/machine/C").c_str(), &status) || !S_ISDIR(status.st_mode) ||
        stat((folder + "/machine/C.registry").c_str(), &status) || !S_ISREG(status.st_mode))
    {
        __android_log_print(ANDROID_LOG_ERROR, "Neo98", "Missing private drive or registry journal");
        ANativeActivity_finish(activity);
        return true;
    }
    auto *guest = new Guest;
    guest->activity = activity;
    guest->folder = folder;
    guest->program = path;
    activity->instance = guest;
    auto callbacks = activity->callbacks;
    callbacks->onNativeWindowCreated = [](ANativeActivity *a, ANativeWindow *w) {
        ANativeWindow_setBuffersGeometry(w, 0, 0, WINDOW_FORMAT_RGBA_8888);
        Update(a, [&](Guest &state) { state.window = w; state.redraw = true; });
    };
    callbacks->onNativeWindowDestroyed = [](ANativeActivity *a, ANativeWindow *) {
        Update(a, [](Guest &state) { state.window = nullptr; });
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
    callbacks->onResume = [](ANativeActivity *a) {
        Update(a, [](Guest &state) { state.resumed = true; state.redraw = true; });
    };
    callbacks->onPause = [](ANativeActivity *a) {
        Update(a, [](Guest &state) { state.resumed = false; });
    };
    callbacks->onDestroy = [](ANativeActivity *a) {
        auto &state = State(a);
        state.stop = true;
        state.worker.join();
        delete &state;
        a->instance = nullptr;
    };
    guest->worker = std::thread(&Guest::Run, guest);
    return true;
}
