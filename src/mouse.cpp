#include "mouse.h"

#include <windows.h>
#include <algorithm>
#include <atomic>

namespace mouse {
namespace {
constexpr UINT kListen = WM_APP + 1;
std::atomic<long> g_x{0}, g_y{0};
std::atomic<int> g_clicks{0}, g_ups{0}, g_right{0}, g_wheel{0};
std::atomic<bool> g_down{false};
struct Press { uint8_t key, scan, up; };
Press g_keys[256];
std::atomic<uint32_t> g_put{0}, g_got{0};
bool g_held[256] = {};  // the thread's own
HANDLE g_thread = nullptr, g_done = nullptr;
DWORD g_id = 0;
bool g_on = false;
float g_atX = 640, g_atY = 360;

bool ours() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}
LRESULT CALLBACK onMouse(int code, WPARAM what, LPARAM at) {
    if (code != HC_ACTION || !ours()) return CallNextHookEx(nullptr, code, what, at);
    const auto& m = *reinterpret_cast<const MSLLHOOKSTRUCT*>(at);
    POINT now;
    switch (what) {
        case WM_MOUSEMOVE:
            if (GetCursorPos(&now)) {
                g_x += m.pt.x - now.x;
                g_y += m.pt.y - now.y;
            }
            break;
        case WM_LBUTTONDOWN: g_down = true; ++g_clicks; return 1;
        case WM_LBUTTONUP:
            if (!g_down) break;  // pressed before the screen opened: the game waits for this one
            g_down = false;
            ++g_ups;
            return 1;
        case WM_RBUTTONDOWN: ++g_right; return 1;
        case WM_RBUTTONUP: case WM_MBUTTONDOWN: case WM_MBUTTONUP: return 1;
        case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(m.mouseData) > 0 ? 1 : -1; return 1;
        default: break;
    }
    return CallNextHookEx(nullptr, code, what, at);
}
LRESULT CALLBACK onKeys(int code, WPARAM what, LPARAM at) {
    if (code == HC_ACTION && ours()) {
        const auto& k = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(at);
        const bool up = what == WM_KEYUP || what == WM_SYSKEYUP;
        if (k.vkCode < 256 && (up || !g_held[k.vkCode]) && g_put - g_got < 255) {
            g_held[k.vkCode] = !up;
            g_keys[g_put % 256] = {uint8_t(k.vkCode), uint8_t(k.scanCode), uint8_t(up)};
            ++g_put;
        }
    }
    return CallNextHookEx(nullptr, code, what, at);
}
DWORD WINAPI run(void* ready) {
    MSG m;
    PeekMessageW(&m, nullptr, WM_USER, WM_USER, PM_NOREMOVE);  // makes the queue
    SetEvent(ready);
    HHOOK hook = nullptr, keys = nullptr;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (m.message != kListen) continue;
        if (m.wParam && !hook) hook = SetWindowsHookExW(WH_MOUSE_LL, onMouse, GetModuleHandleW(nullptr), 0);
        if (m.wParam && !keys) {
            for (int i = 0; i < 256; ++i) g_held[i] = (GetAsyncKeyState(i) & 0x8000) != 0;  // still down from before: no press
            keys = SetWindowsHookExW(WH_KEYBOARD_LL, onKeys, GetModuleHandleW(nullptr), 0);
        }
        if (!m.wParam && keys) { UnhookWindowsHookEx(keys); keys = nullptr; }
        if (!m.wParam && hook) { UnhookWindowsHookEx(hook); hook = nullptr; }
    }
    if (hook) UnhookWindowsHookEx(hook);
    if (keys) UnhookWindowsHookEx(keys);
    SetEvent(g_done);
    ExitThread(0);  // from here on none of the mod's own code runs
}
void clear() { g_x = g_y = 0; g_clicks = g_ups = g_right = g_wheel = 0; g_down = false; g_got = g_put.load(); }
}  // namespace

void start() {
    if (g_thread) return;
    const HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!ready || !g_done) return;
    g_thread = CreateThread(nullptr, 0, run, ready, 0, &g_id);
    if (g_thread) WaitForSingleObject(ready, 1000);
    CloseHandle(ready);
}
void stop() {
    if (!g_thread) return;
    PostThreadMessageW(g_id, WM_QUIT, 0, 0);
    // Not for the thread itself: while a module unloads, no thread can end.
    if (WaitForSingleObject(g_done, 2000) == WAIT_OBJECT_0) Sleep(20);
    CloseHandle(g_thread);
    g_thread = nullptr;
}
void listen(bool on) {
    if (on == g_on || !g_thread) return;
    g_on = on;
    clear();
    PostThreadMessageW(g_id, kListen, on, 0);
}
bool key(unsigned long* key, unsigned char* scan, bool* up) {
    if (g_got == g_put) return false;
    const Press p = g_keys[g_got % 256];
    ++g_got;
    *key = p.key;
    *scan = p.scan;
    *up = p.up != 0;
    return true;
}
void put(float x, float y) { g_atX = x; g_atY = y; }
Now look() {
    RECT r{};
    GetClientRect(GetForegroundWindow(), &r);
    const float k = r.bottom > 0 ? 720.0f / float(r.bottom) : 0.5f;
    const long dx = g_x.exchange(0), dy = g_y.exchange(0);
    g_atX = std::clamp(g_atX + float(dx) * k, 0.0f, 1279.0f);
    g_atY = std::clamp(g_atY + float(dy) * k, 0.0f, 719.0f);
    return {g_atX, g_atY, g_down, g_clicks.exchange(0), g_ups.exchange(0), g_right.exchange(0), g_wheel.exchange(0), dx || dy};
}
}  // namespace mouse
