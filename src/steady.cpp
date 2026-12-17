#include "steady.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstring>

#include "main.h"
#include "patch.h"
#include "refill.h"

namespace steady {
namespace {
// The end of the function that lets the game's pairs of lists change places: pop rsi, then a jump to the change itself.
constexpr uint32_t kJump = 0x511A9C, kNext = 0x511AD0, kWhich = 0xA210D10, kFrame = 0xABBEF44, kLists = 0x92C76F0, kBuild = 1794606036u;
constexpr uint8_t kBefore[] = {0x90, 0x48, 0x83, 0xC4, 0x20, 0x5E};
constexpr uint32_t kFrames = 30;  // without a turn for longer than this, the menu goes
constexpr size_t kDataAt = 0x100;
static_assert(refill::kSize <= kDataAt);

refill::Data* g_data = nullptr;
int32_t g_old = 0;
bool g_on = false;
uint8_t g_now[sizeof refill::Data::pictures];
uint32_t g_count = 0;

uint8_t* list() { return reinterpret_cast<uint8_t*>(patch::base() + kLists) + size_t(*reinterpret_cast<volatile int*>(patch::base() + kWhich) & 1) * refill::kList; }

// ---- The words: ViceHook's window shows its last picture until the next turn, so it's put away for that long -------
HANDLE g_thread = nullptr, g_wake = nullptr, g_done = nullptr;
std::atomic<bool> g_open{false}, g_stop{false};

HWND words() {
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, L"ViceHookOverlay", nullptr)) != nullptr;) {
        DWORD pid = 0;
        GetWindowThreadProcessId(w, &pid);
        if (pid == GetCurrentProcessId()) return w;
    }
    return nullptr;
}
bool gameInFront() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}
DWORD WINAPI watch(void*) {
    bool away = false;
    while (!g_stop) {
        const bool open = g_open;
        const bool hide = open && (g_data->still >= 2 || !g_data->left);
        if (hide) {  // again each time: ViceHook shows it when you come back from another program
            if (const HWND w = words(); w && IsWindowVisible(w)) { ShowWindowAsync(w, SW_HIDE); away = true; }
        } else if (away) {
            if (const HWND w = words(); w && gameInFront()) ShowWindowAsync(w, SW_SHOWNOACTIVATE);
            away = false;
        }
        WaitForSingleObject(g_wake, open ? 10 : INFINITE);
    }
    if (away)
        if (const HWND w = words(); w && gameInFront()) ShowWindowAsync(w, SW_SHOWNOACTIVATE);
    SetEvent(g_done);
    ExitThread(0);  // from here on none of the mod's own code runs
}
}  // namespace

bool arm(std::string* why) {
    if (g_on) return true;
    if (getGameVersion() != kBuild) { *why = "another game build"; return false; }
    const uint64_t b = patch::base(), at = b + kJump;
    const auto* c = reinterpret_cast<const uint8_t*>(at);
    memcpy(&g_old, c + 1, 4);
    if (c[0] != 0xE9 || memcmp(c - sizeof kBefore, kBefore, sizeof kBefore) != 0) { *why = "the end of a frame isn't where this build has it"; return false; }
    if (int64_t(at) + 5 + g_old != int64_t(b + kNext)) { *why = "another mod already uses the end of a frame"; return false; }
    uint8_t* page = patch::reach(kDataAt + sizeof(refill::Data));
    if (!page) { *why = "no free memory near the game"; return false; }
    g_data = reinterpret_cast<refill::Data*>(page + kDataAt);  // all zero: nothing to add
    refill::write(page, {uint64_t(g_data), b + kFrame, b + kWhich, b + kLists, b + kNext});
    FlushInstructionCache(GetCurrentProcess(), page, refill::kSize);
    g_on = patch::write4(at + 1, int32_t(int64_t(page) - int64_t(at + 5)));
    if (!g_on) { *why = "the game's code can't be changed"; return false; }
    g_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    g_done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (g_wake && g_done) g_thread = CreateThread(nullptr, 0, watch, nullptr, 0, nullptr);
    return true;
}
void disarm() {
    if (g_thread) {
        g_stop = true;
        SetEvent(g_wake);
        // Not for the thread itself: while a module unloads, no thread can end.
        if (WaitForSingleObject(g_done, 2000) == WAIT_OBJECT_0) Sleep(20);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    if (g_data) g_data->count = 0;
    if (g_on && patch::write4(patch::base() + kJump + 1, g_old)) g_on = false;  // the page stays: the game may be in it
}

uint32_t drawn() { return g_on ? *reinterpret_cast<volatile uint32_t*>(list() + refill::kCountAt) : 0; }
void took(uint32_t before) {
    const uint32_t now = drawn();
    if (now != before + 1 || now > refill::kMost || g_count >= refill::kMost) return;  // no room, or the game drew too just then
    memcpy(g_now + size_t(g_count++) * refill::kEach, list() + size_t(before) * refill::kEach, refill::kEach);
}
void publish() {
    if (!g_on) return;
    g_data->count = 0;  // the end of a frame in between finds nothing rather than half of it
    memcpy(g_data->pictures, g_now, size_t(g_count) * refill::kEach);
    g_data->left = kFrames;
    g_data->fresh = 1;
    MemoryBarrier();
    g_data->count = g_count;
    if (g_open != (g_count > 0)) {
        g_open = g_count > 0;
        SetEvent(g_wake);
    }
    g_count = 0;
}
bool resumed() { return g_on && InterlockedExchange(reinterpret_cast<volatile LONG*>(&g_data->paused), 0) != 0; }
}  // namespace steady
