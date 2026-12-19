#include "gipad.h"

#include <windows.h>
#include <cfgmgr32.h>
#include <algorithm>
#include <cstring>
#include <cwctype>
#include <string>

#include "kerosene.h"
#include "main.h"

namespace gipad {
namespace {
// GameInput (GDK GameInput.h v0, as larp's gameinput.rs makes it): IGameInput slot 4 GetCurrentReading(kind, device,
// IGameInputReading**); IGameInputReading slot 2 Release, slot 22 GetGamepadState.
constexpr uint32_t kKindGamepad = 0x40000;
constexpr int kSlotPad = 22;
using CreateFn = HRESULT(WINAPI*)(void** out);
using CurrentFn = HRESULT(WINAPI*)(void* self, uint32_t kind, void* device, void** out);
using ReleaseFn = ULONG(WINAPI*)(void* self);

void* g_input = nullptr;          // the layer's IGameInput, made once through the game's import and kept
gistub::Data* g_d = nullptr;
bool g_given = false;             // given up: said so in the log
uint64_t g_next = 0;

bool readable(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (!p || !VirtualQuery(p, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT) return false;
    if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
    return static_cast<const uint8_t*>(p) + n <= static_cast<const uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
}

// GameInputCreate as the game imported it. larp and its forks point the import directory at its empty last entry
// once they have bound the imports, so the entry is also looked for by the name it points at (as Kerosene does).
CreateFn importOf(uint8_t* base) {
    const auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    const DWORD size = nt->OptionalHeader.SizeOfImage;
    const auto fromEntry = [&](const IMAGE_IMPORT_DESCRIPTOR& d) -> CreateFn {
        if (!d.FirstThunk || d.FirstThunk >= size) return nullptr;
        const uintptr_t fn = uintptr_t(reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d.FirstThunk)->u1.Function);
        return fn && (fn < uintptr_t(base) || fn >= uintptr_t(base) + size) && !(fn >> 63) ? reinterpret_cast<CreateFn>(fn) : nullptr;
    };
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (dir.VirtualAddress && dir.VirtualAddress < size)
        for (auto* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name && d->Name < size; ++d)
            if (_stricmp(reinterpret_cast<char*>(base + d->Name), "gameinput.dll") == 0) return fromEntry(*d);
    static const char kName[] = "GameInput.dll";
    const auto* sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if ((sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) || !(sec[i].Characteristics & IMAGE_SCN_MEM_READ) || sec[i].VirtualAddress >= size) continue;
        uint8_t* lo = base + sec[i].VirtualAddress;
        const size_t len = std::min<size_t>(sec[i].Misc.VirtualSize, size - sec[i].VirtualAddress);
        if (!readable(lo, len)) continue;
        for (size_t k = 0; k + sizeof kName <= len; ++k) {
            if (lo[k] != 'G' || memcmp(lo + k, kName, sizeof kName) != 0) continue;
            const DWORD rva = DWORD(lo + k - base);
            for (size_t j = 12; j + 8 <= len; j += 4) {
                DWORD v;
                memcpy(&v, lo + j, 4);
                if (v != rva) continue;
                IMAGE_IMPORT_DESCRIPTOR d;
                memcpy(&d, lo + j - 12, sizeof d);
                if (CreateFn f = fromEntry(d)) return f;
            }
        }
    }
    return nullptr;
}

// 0: done; 1: not yet (no game, or the layer has no pad reading yet: it makes one once it sees a pad); 2: can't.
int install() {
    if (!g_input) {
        auto* base = static_cast<uint8_t*>(getGameBase());
        if (!base) return 1;
        const CreateFn create = importOf(base);
        if (!create) return 2;
        void* in = nullptr;
        if (FAILED(create(&in)) || !in) return 2;
        g_input = in;  // kept: asked for readings while the game runs
    }
    void** ivt = *static_cast<void***>(g_input);
    void* reading = nullptr;
    if (FAILED(reinterpret_cast<CurrentFn>(ivt[4])(g_input, kKindGamepad, nullptr, &reading)) || !reading) return 1;
    void** vt = *static_cast<void***>(reading);
    int r = 2;
    if (readable(vt + kSlotPad, sizeof(void*))) {
        void* cur = vt[kSlotPad];
        if (gistub::Data* d = gistub::at(cur)) {  // ours from before a hot reload
            g_d = d;
            r = 0;
        } else if (readable(cur, 1)) {
            gistub::Data* fresh = nullptr;
            if (void* code = gistub::make(cur, &fresh)) {
                DWORD old = 0;
                if (VirtualProtect(vt + kSlotPad, sizeof(void*), PAGE_READWRITE, &old)) {
                    InterlockedExchangePointer(vt + kSlotPad, code);
                    VirtualProtect(vt + kSlotPad, sizeof(void*), old, &old);
                    g_d = fresh;
                    r = 0;
                }  // else the stub stays unused: harmless
            }
        }
    }
    reinterpret_cast<ReleaseFn>(vt[2])(reading);
    return r;
}
int installGuarded() { __try { return install(); } __except (EXCEPTION_EXECUTE_HANDLER) { return 3; } }

int readRaw(gistub::State* out) {
    void** ivt = *static_cast<void***>(g_input);
    void* reading = nullptr;
    if (FAILED(reinterpret_cast<CurrentFn>(ivt[4])(g_input, kKindGamepad, nullptr, &reading)) || !reading) return 0;
    void** vt = *static_cast<void***>(reading);
    const bool ok = reinterpret_cast<gistub::PadFn>(g_d->orig)(reading, out);  // below our stub: the real pad
    reinterpret_cast<ReleaseFn>(vt[2])(reading);
    return ok ? 1 : 0;
}
int readGuarded(gistub::State* out) { __try { return readRaw(out); } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; } }
}  // namespace

void tick() {
    if (g_d || g_given || GetTickCount64() < g_next) return;
    g_next = GetTickCount64() + 3000;
    switch (installGuarded()) {
        case 0: util::log("controller: the game's own pad input is ours while the screen is open (any pad, PlayStation ones too)"); break;
        case 1: break;  // again in 3 s
        default: g_given = true; util::log("controller: the game's own pad input couldn't be reached: a PlayStation pad the layer reads itself isn't kept from the game"); break;
    }
}

bool read(gistub::State* out) {
    *out = {};
    if (!g_d) return false;
    const int r = readGuarded(out);
    if (r < 0) {
        g_d = nullptr;  // a fault: leave it alone from now on
        g_given = true;
        util::log("controller: a fault reading the game's pad input: left alone");
    }
    if (r != 1) *out = {};
    return r == 1;
}

void keep(Keep what, uint32_t xinput) {
    if (!g_d) return;
    const uint64_t t = GetTickCount64() + 400;
    g_d->keep = what == Keep::All ? 0u : ~gistub::fromXInput(xinput);
    g_d->zeroUntil = what == Keep::All ? t : 0;
    g_d->until = what == Keep::Nothing ? 0 : t;
}

Sony sony() {
    static Sony was = Sony::None;
    static uint64_t next = 0;
    if (GetTickCount64() < next) return was;
    next = GetTickCount64() + 3000;
    ULONG n = 0;
    GUID hid = {0x4D1E55B2, 0xF16F, 0x11CF, {0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30}};  // GUID_DEVINTERFACE_HID
    if (CM_Get_Device_Interface_List_SizeW(&n, &hid, nullptr, CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS || n < 2) return was = Sony::None;
    std::wstring list(n, L'\0');
    if (CM_Get_Device_Interface_ListW(&hid, nullptr, list.data(), n, CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS) return was;
    Sony found = Sony::None;
    for (const wchar_t* p = list.c_str(); *p; p += wcslen(p) + 1) {
        std::wstring s = p;
        for (wchar_t& c : s) c = towlower(c);
        if (s.find(L"vid_054c") == std::wstring::npos && s.find(L"vid&0002054c") == std::wstring::npos) continue;  // USB, Bluetooth
        if (s.find(L"pid_0ce6") != std::wstring::npos || s.find(L"pid&0ce6") != std::wstring::npos ||
            s.find(L"pid_0df2") != std::wstring::npos || s.find(L"pid&0df2") != std::wstring::npos) return was = Sony::DualSense;
        for (const wchar_t* id : {L"pid_05c4", L"pid&05c4", L"pid_09cc", L"pid&09cc", L"pid_0ba0", L"pid&0ba0"})
            if (s.find(id) != std::wstring::npos) found = Sony::DualShock4;
    }
    return was = found;
}

void disarm() {
    if (g_d) g_d->until = g_d->zeroUntil = 0;
    g_d = nullptr;
}
}  // namespace gipad
