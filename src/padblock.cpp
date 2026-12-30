#include "padblock.h"

#include <windows.h>
#include <psapi.h>
#include <xinput.h>
#include <intrin.h>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace padblock {
namespace {
std::atomic<bool> g_on{false};
struct Range { uintptr_t lo = 0, hi = 0; };
Range g_readers[2];  // ViceHook (or VISE's ViceHook.dll and its core): they read the real controller through the same calls
bool fromHook(const void* ret) {
    for (const Range& r : g_readers)
        if (uintptr_t(ret) >= r.lo && uintptr_t(ret) < r.hi) return true;
    return false;
}
Range rangeOf(const wchar_t* dll) {
    MODULEINFO mi{};
    const HMODULE m = GetModuleHandleW(dll);
    if (!m || !GetModuleInformation(GetCurrentProcess(), m, &mi, sizeof mi)) return {};
    return {uintptr_t(mi.lpBaseOfDll), uintptr_t(mi.lpBaseOfDll) + mi.SizeOfImage};
}

using Button = uint8_t (*)(void*, int);  // bool SDL_GetGamepadButton(SDL_Gamepad*, SDL_GamepadButton)
using Axis = int16_t (*)(void*, int);    // Sint16 SDL_GetGamepadAxis(SDL_Gamepad*, SDL_GamepadAxis)
using XGet = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
Button g_button = nullptr;
Axis g_axis = nullptr;
XGet g_xget = nullptr;

uint8_t myButton(void* g, int b) { return g_on && !fromHook(_ReturnAddress()) ? 0 : g_button(g, b); }
int16_t myAxis(void* g, int a) { return g_on && !fromHook(_ReturnAddress()) ? 0 : g_axis(g, a); }
DWORD WINAPI myXGet(DWORD i, XINPUT_STATE* s) {
    const DWORD r = g_xget(i, s);
    if (r == ERROR_SUCCESS && s && g_on && !fromHook(_ReturnAddress())) memset(&s->Gamepad, 0, sizeof s->Gamepad);
    return r;
}

// SDL's two calls already start with a jump (larp's or ViceHook's own): that jump now goes to a stub of ours first,
// which goes on to where it went before. Newer SDL (3.4, VODKA) starts them with jmp [rip+x] through its own table:
// there the table's pointer is swapped instead.
struct Jump { uint8_t* at = nullptr; int32_t was = 0; void** slot = nullptr; void* old = nullptr; };
Jump g_jumps[2];
uint8_t* stubNear(const uint8_t* to, void* fn) {  // jmp [rip]; dq fn: within reach of a 32-bit jump
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    const uintptr_t step = si.dwAllocationGranularity, from = uintptr_t(to) & ~(step - 1);
    for (uintptr_t d = step; d < 0x7F000000; d += step)
        for (const int side : {-1, 1}) {
            const uintptr_t a = side < 0 ? from - d : from + d;
            auto* p = static_cast<uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(a), 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
            if (!p) continue;
            const uint8_t code[6] = {0xFF, 0x25, 0, 0, 0, 0};
            memcpy(p, code, 6);
            memcpy(p + 6, &fn, 8);
            DWORD old;
            VirtualProtect(p, 4096, PAGE_EXECUTE_READ, &old);
            return p;
        }
    return nullptr;
}
bool rel(uint8_t* at, int32_t v) {  // one 4-byte store inside one cache line: the game sees the old jump or the new
    DWORD old;
    if (!VirtualProtect(at + 1, 4, PAGE_EXECUTE_READWRITE, &old)) return false;
    *reinterpret_cast<volatile int32_t*>(at + 1) = v;
    VirtualProtect(at + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, 5);
    return true;
}
bool setSlot(void** slot, void* v);
bool jumpVia(Jump& j, uint8_t* at, void* fn, void** before) {
    if (!at) return false;
    const int skip = at[0] == 0x48 && at[1] == 0xFF && at[2] == 0x25 ? 3 : at[0] == 0xFF && at[1] == 0x25 ? 2 : 0;
    if (skip) {  // jmp [rip+x]
        int32_t r;
        memcpy(&r, at + skip, 4);
        auto** slot = reinterpret_cast<void**>(at + skip + 4 + r);
        if ((uintptr_t(slot) & 7) || !*slot) return false;
        *before = *slot;
        if (!setSlot(slot, fn)) return false;
        j = {at, 0, slot, *before};
        return true;
    }
    if (at[0] != 0xE9 || (uintptr_t(at) & 63) > 59) return false;
    int32_t r;
    memcpy(&r, at + 1, 4);
    *before = at + 5 + r;
    uint8_t* s = stubNear(at, fn);
    if (!s) return false;
    const int64_t to = s - (at + 5);
    if (to != int32_t(to) || !rel(at, int32_t(to))) return false;
    j = {at, r};
    return true;
}

// XInput: the layer's own import of XInputGetState.
void** g_slot = nullptr;
void* g_slotWas = nullptr;
// The mouse: the layer's own import of GetRawInputData. larp and VODKA turn the camera with the raw mouse counts
// themselves, past the cursor and past the game: while the screen is open those counts are 0 (buttons pass).
using RawGet = UINT(WINAPI*)(HRAWINPUT, UINT, LPVOID, PUINT, UINT);
RawGet g_rawGet = nullptr;
void** g_rawSlot = nullptr;
UINT WINAPI myRawGet(HRAWINPUT h, UINT cmd, LPVOID data, PUINT size, UINT header) {
    const UINT r = g_rawGet(h, cmd, data, size, header);
    if (g_on && cmd == RID_INPUT && data && r != UINT(-1) && r >= sizeof(RAWINPUTHEADER) + offsetof(RAWMOUSE, ulExtraInformation)) {
        auto* in = static_cast<RAWINPUT*>(data);
        if (in->header.dwType == RIM_TYPEMOUSE && !(in->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) in->data.mouse.lLastX = in->data.mouse.lLastY = 0;
    }
    return r;
}
// The same for the whole queue at once, as a native layer's mouse thread may read it.
using RawBuf = UINT(WINAPI*)(PRAWINPUT, PUINT, UINT);
RawBuf g_rawBuf = nullptr;
void** g_bufSlot = nullptr;
UINT WINAPI myRawBuf(PRAWINPUT data, PUINT size, UINT header) {
    const UINT n = g_rawBuf(data, size, header);
    if (g_on && data && n != UINT(-1)) {
        RAWINPUT* in = data;
        for (UINT i = 0; i < n; ++i) {
            if (in->header.dwType == RIM_TYPEMOUSE && !(in->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) in->data.mouse.lLastX = in->data.mouse.lLastY = 0;
            in = reinterpret_cast<RAWINPUT*>((uintptr_t(in) + in->header.dwSize + 7) & ~uintptr_t(7));  // NEXTRAWINPUTBLOCK
        }
    }
    return n;
}
void** importSlot(HMODULE m, const char* dll, const char* fn) {
    auto* b = reinterpret_cast<uint8_t*>(m);
    const auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(b + reinterpret_cast<IMAGE_DOS_HEADER*>(b)->e_lfanew);
    const IMAGE_DATA_DIRECTORY& d = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!d.VirtualAddress) return nullptr;
    for (auto* imp = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(b + d.VirtualAddress); imp->Name; ++imp) {
        if (_stricmp(reinterpret_cast<char*>(b + imp->Name), dll) != 0 || !imp->OriginalFirstThunk) continue;
        auto* names = reinterpret_cast<IMAGE_THUNK_DATA*>(b + imp->OriginalFirstThunk);
        auto* slots = reinterpret_cast<IMAGE_THUNK_DATA*>(b + imp->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
            if (strcmp(reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(b + names->u1.AddressOfData)->Name, fn) == 0) return reinterpret_cast<void**>(&slots->u1.Function);
        }
    }
    return nullptr;
}
// larp and its forks are the .exe itself; a native build (Vodka Continued 1.1.4) reads the mouse and the controller in a
// DLL beside it (hustler_game.dll). So: the .exe, then the DLLs in its folder.
void** layerSlot(const char* dll, const char* fn) {
    const HMODULE exe = GetModuleHandleW(nullptr);
    if (void** s = importSlot(exe, dll, fn)) return s;
    wchar_t home[MAX_PATH] = {}, path[MAX_PATH] = {};
    GetModuleFileNameW(exe, home, MAX_PATH);
    wchar_t* end = wcsrchr(home, L'\\');
    if (!end) return nullptr;
    const size_t len = size_t(end - home) + 1;
    HMODULE all[1024];
    DWORD bytes = 0;
    if (!EnumProcessModules(GetCurrentProcess(), all, sizeof all, &bytes)) return nullptr;
    for (DWORD i = 0; i < bytes / sizeof(HMODULE) && i < 1024; ++i) {
        const DWORD n = GetModuleFileNameW(all[i], path, MAX_PATH);
        if (all[i] == exe || n <= len || n >= MAX_PATH || _wcsnicmp(path, home, len) != 0 || wcschr(path + len, L'\\')) continue;
        if (void** s = importSlot(all[i], dll, fn)) return s;
    }
    return nullptr;
}
bool setSlot(void** slot, void* v) {
    DWORD old;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) return false;
    InterlockedExchangePointer(slot, v);
    VirtualProtect(slot, sizeof(void*), old, &old);
    return true;
}
void undo(Jump& j) {
    if (j.slot) setSlot(j.slot, j.old);
    else if (j.at) rel(j.at, j.was);
    j = {};
}
}  // namespace

bool arm(std::string* why) {
    if (g_jumps[0].at || g_slot || g_rawSlot) return true;
    if (void** s = layerSlot("user32.dll", "GetRawInputData")) {
        g_rawGet = reinterpret_cast<RawGet>(*s);
        if (setSlot(s, reinterpret_cast<void*>(&myRawGet))) g_rawSlot = s;
    }
    if (void** s = layerSlot("user32.dll", "GetRawInputBuffer")) {
        g_rawBuf = reinterpret_cast<RawBuf>(*s);
        if (setSlot(s, reinterpret_cast<void*>(&myRawBuf))) g_bufSlot = s;
    }
    g_readers[0] = rangeOf(L"ViceHook.dll");
    g_readers[1] = rangeOf(L"vise_core.dll");  // under VISE the bridge asks VISE's core for the pad
    if (!g_readers[0].lo) { *why = "ViceHook isn't loaded"; return false; }
    bool any = false;
    if (const HMODULE sdl = GetModuleHandleW(L"SDL3.dll")) {
        auto* b = reinterpret_cast<uint8_t*>(GetProcAddress(sdl, "SDL_GetGamepadButton"));
        auto* a = reinterpret_cast<uint8_t*>(GetProcAddress(sdl, "SDL_GetGamepadAxis"));
        void *pb = nullptr, *pa = nullptr;
        if (jumpVia(g_jumps[0], b, reinterpret_cast<void*>(&myButton), &pb)) {
            g_button = reinterpret_cast<Button>(pb);
            if (jumpVia(g_jumps[1], a, reinterpret_cast<void*>(&myAxis), &pa)) {
                g_axis = reinterpret_cast<Axis>(pa);
                any = true;
            } else {
                undo(g_jumps[0]);
            }
        }
    }
    if (void** s = layerSlot("xinput1_4.dll", "XInputGetState")) {
        g_xget = reinterpret_cast<XGet>(*s);
        if (setSlot(s, reinterpret_cast<void*>(&myXGet))) {
            g_slot = s;
            g_slotWas = reinterpret_cast<void*>(g_xget);
            any = true;
        }
    }
    if (!any) *why = "the game's controller calls aren't the known ones";
    return any;
}
void disarm() {
    g_on = false;
    if (g_slot) setSlot(g_slot, g_slotWas);
    g_slot = nullptr;
    if (g_rawSlot) setSlot(g_rawSlot, reinterpret_cast<void*>(g_rawGet));
    g_rawSlot = nullptr;
    if (g_bufSlot) setSlot(g_bufSlot, reinterpret_cast<void*>(g_rawBuf));
    g_bufSlot = nullptr;
    for (Jump& j : g_jumps) undo(j);
    Sleep(20);  // a call that is under way finishes before the mod goes
}
void set(bool on) { g_on = on; }
bool mouse() { return g_rawSlot != nullptr; }
}  // namespace padblock
