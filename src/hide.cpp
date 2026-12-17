// The game asks, for each person who can perceive you, whether you carry a visible long gun: the call at 0x050AE77A
// to 0x001EEDB0 (weapon map -> the gun, or null). Only people's "visible weapon" reaction uses that answer.
// The call goes through a small piece of code that lives on its own page, so nothing of this DLL is on the game's
// path: it stays valid even while the plugin is being reloaded. The page is found again after a reload.
#include "hide.h"

#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cstring>

#include "main.h"
#include "patch.h"

namespace hide {
namespace {
constexpr uint32_t kCall = 0x050AE77A, kAsk = 0x001EEDB0, kPlayer = 0x0AB56E38;
constexpr uint8_t kAskHead[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x68};
constexpr uint8_t kAfter[] = {0x48, 0x85, 0xC0};  // test rax, rax: the answer is checked for null right after
constexpr uint32_t kBuild = 1794606036u;
constexpr size_t kDataAt = 0x80;
struct Data { volatile LONG on; volatile LONG count; };

uint8_t* g_page = nullptr;
bool g_on = false;
int32_t g_old = 0;

using patch::base, patch::write4;
Data* data() { return g_page ? reinterpret_cast<Data*>(g_page + kDataAt) : nullptr; }

bool build() {
    if (g_page) return true;
    const uint64_t b = base();
    g_page = patch::reach(0x1000);
    if (!g_page) return false;
    const uint64_t ask = b + kAsk, dat = uint64_t(g_page) + kDataAt, who = b + kPlayer;
    uint8_t c[0x80];
    memset(c, 0xCC, sizeof c);
    size_t n = 0;
    const auto put = [&](std::initializer_list<int> v) { for (int x : v) c[n++] = uint8_t(x); };
    const auto put8 = [&](uint64_t v) { memcpy(c + n, &v, 8); n += 8; };
    put({0x53});                          // push rbx
    put({0x48, 0x83, 0xEC, 0x20});        // sub rsp, 20h
    put({0x48, 0x89, 0xCB});              // mov rbx, rcx          the weapon map
    put({0x48, 0xB8}); put8(ask);         // mov rax, ask
    put({0xFF, 0xD0});                    // call rax
    put({0x48, 0x85, 0xC0});              // test rax, rax
    put({0x74, 0}); const size_t j1 = n;  // jz out
    put({0x49, 0xB8}); put8(dat);         // mov r8, data
    put({0x41, 0x83, 0x38, 0x00});        // cmp dword [r8], 0
    put({0x74, 0}); const size_t j2 = n;  // jz out
    put({0x48, 0xB9}); put8(who);         // mov rcx, &player
    put({0x48, 0x8B, 0x09});              // mov rcx, [rcx]
    put({0x48, 0x39, 0x4B, 0x10});        // cmp [rbx+10h], rcx    whose weapons these are
    put({0x75, 0}); const size_t j3 = n;  // jne out
    put({0x33, 0xC0});                    // xor eax, eax
    put({0xF0, 0x41, 0xFF, 0x40, 0x04});  // lock inc dword [r8+4]
    for (size_t j : {j1, j2, j3}) c[j - 1] = uint8_t(n - j);
    put({0x48, 0x83, 0xC4, 0x20, 0x5B, 0xC3});  // add rsp, 20h / pop rbx / ret
    static_assert(kDataAt >= 0x70);
    memcpy(g_page, c, sizeof c);
    memset(g_page + kDataAt, 0, sizeof(Data));
    FlushInstructionCache(GetCurrentProcess(), g_page, 0x80);
    return true;
}
}  // namespace

bool arm(std::string* why) {
    if (g_on) return true;
    if (getGameVersion() != kBuild) { *why = "another game build"; return false; }
    const uint64_t at = base() + kCall;
    const auto* c = reinterpret_cast<const uint8_t*>(at);
    int32_t rel = 0;
    memcpy(&rel, c + 1, 4);
    if (c[0] != 0xE8 || memcmp(c + 5, kAfter, sizeof kAfter) != 0) { *why = "the check isn't where this build has it"; return false; }
    if (int64_t(at) + 5 + rel != int64_t(base() + kAsk)) { *why = "another mod already uses this check"; return false; }
    if (memcmp(reinterpret_cast<const void*>(base() + kAsk), kAskHead, sizeof kAskHead) != 0) { *why = "the check itself was changed"; return false; }
    if (!build()) { *why = "no free memory near the game"; return false; }
    g_old = rel;
    g_on = write4(at + 1, int32_t(int64_t(g_page) - int64_t(at + 5)));
    if (!g_on) *why = "the game's code can't be changed";
    return g_on;
}
void disarm() {
    if (Data* d = data()) InterlockedExchange(&d->on, 0);
    if (g_on && write4(base() + kCall + 1, g_old)) g_on = false;
}
void set(bool on) { if (Data* d = data()) InterlockedExchange(&d->on, on ? 1 : 0); }
bool armed() { return g_on; }
unsigned answered() { const Data* d = data(); return d ? unsigned(d->count) : 0; }
}  // namespace hide
