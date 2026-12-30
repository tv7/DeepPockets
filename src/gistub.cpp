#include "gistub.h"

#include <windows.h>
#include <cstring>
#include <initializer_list>

namespace gistub {
namespace {
// push rsi / push rbx / sub rsp,28h / mov rsi,rdx / mov r10,d / call [r10] / mov ebx,eax / test bl,bl / je done /
// test rsi,rsi / je done / mov r10,d / call [r10+10h] / mov r10,d / cmp rax,[r10+8] / jae z /
// mov r11d,[r10+18h] / and [rsi],r11d / z: cmp rax,[r10+20h] / jae done / xor r11d,r11d / mov [rsi+4],r11 /
// mov [rsi+0Ch],r11 / mov [rsi+14h],r11 / done: mov eax,ebx / add rsp,28h / pop rbx / pop rsi / ret
// (the stack is 16-aligned at both calls, with their 32 bytes of shadow space). Run by tests/test_core.cpp.
constexpr unsigned char kCode[] = {
    0x56, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xD6,
    0x49, 0xBA, 0, 0, 0, 0, 0, 0, 0, 0,  // 9: mov r10, d (imm at 11)
    0x41, 0xFF, 0x12,                    // 19: call [r10]
    0x89, 0xC3, 0x84, 0xDB,
    0x74, 0x3F,                          // 26: je done (91)
    0x48, 0x85, 0xF6,
    0x74, 0x3A,                          // 31: je done
    0x49, 0xBA, 0, 0, 0, 0, 0, 0, 0, 0,  // 33: mov r10, d (imm at 35)
    0x41, 0xFF, 0x52, 0x10,              // 43: call [r10+10h]
    0x49, 0xBA, 0, 0, 0, 0, 0, 0, 0, 0,  // 47: mov r10, d (imm at 49)
    0x49, 0x3B, 0x42, 0x08,              // 57: cmp rax,[r10+8]
    0x73, 0x07,                          // 61: jae z (70)
    0x45, 0x8B, 0x5A, 0x18,              // 63: mov r11d,[r10+18h]
    0x44, 0x21, 0x1E,                    // 67: and [rsi],r11d
    0x49, 0x3B, 0x42, 0x20,              // 70: z: cmp rax,[r10+20h]
    0x73, 0x0F,                          // 74: jae done (91)
    0x45, 0x31, 0xDB,                    // 76: xor r11d,r11d
    0x4C, 0x89, 0x5E, 0x04,              // 79: mov [rsi+4],r11
    0x4C, 0x89, 0x5E, 0x0C,              // 83: mov [rsi+0Ch],r11
    0x4C, 0x89, 0x5E, 0x14,              // 87: mov [rsi+14h],r11
    0x89, 0xD8,                          // 91: done: mov eax,ebx
    0x48, 0x83, 0xC4, 0x28, 0x5B, 0x5E, 0xC3,
};
static_assert(sizeof(kCode) == 100);
constexpr size_t kImm[] = {11, 35, 49};

bool readable(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (!p || !VirtualQuery(p, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT) return false;
    if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
    return static_cast<const uint8_t*>(p) + n <= static_cast<const uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
}
}  // namespace

void* make(void* orig, Data** data) {
    auto* d = static_cast<Data*>(VirtualAlloc(nullptr, sizeof(Data), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!d) return nullptr;
    *d = {orig, 0, reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetTickCount64")), ~0u, kMagic, 0};
    auto* code = static_cast<uint8_t*>(VirtualAlloc(nullptr, sizeof kCode, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    DWORD old = 0;
    if (!code || !d->now) {
        if (code) VirtualFree(code, 0, MEM_RELEASE);
        VirtualFree(d, 0, MEM_RELEASE);
        return nullptr;
    }
    memcpy(code, kCode, sizeof kCode);
    for (const size_t i : kImm) memcpy(code + i, &d, sizeof d);
    if (!VirtualProtect(code, sizeof kCode, PAGE_EXECUTE_READ, &old)) {
        VirtualFree(code, 0, MEM_RELEASE);
        VirtualFree(d, 0, MEM_RELEASE);
        return nullptr;
    }
    FlushInstructionCache(GetCurrentProcess(), code, sizeof kCode);
    *data = d;
    return code;  // never freed, like d
}

Data* at(void* code) {
    if (!readable(code, sizeof kCode)) return nullptr;
    const auto* c = static_cast<const uint8_t*>(code);
    for (size_t i = 0; i < sizeof kCode; ++i) {
        bool imm = false;
        for (const size_t k : kImm) imm = imm || (i >= k && i < k + 8);
        if (!imm && c[i] != kCode[i]) return nullptr;
    }
    Data* d = nullptr;
    memcpy(&d, c + kImm[0], sizeof d);
    return readable(d, sizeof(Data)) && d->magic == kMagic ? d : nullptr;
}

namespace {
struct Pair { uint32_t gi, x; };
constexpr Pair kMap[] = {{0x1, 0x10}, {0x2, 0x20}, {0x4, 0x1000}, {0x8, 0x2000}, {0x10, 0x4000}, {0x20, 0x8000},
                         {0x40, 0x1}, {0x80, 0x2}, {0x100, 0x4}, {0x200, 0x8}, {0x400, 0x100}, {0x800, 0x200},
                         {0x1000, 0x40}, {0x2000, 0x80}};  // menu view A B X Y, d-pad, LB RB, LS RS
}  // namespace
uint32_t toXInput(uint32_t gi) {
    uint32_t x = 0;
    for (const Pair& p : kMap)
        if (gi & p.gi) x |= p.x;
    return x;
}
namespace {
// The game's button numbers as GameInput's bits: LB, RB, Y, B, A, X, View, LS, RS, Menu, then the d-pad's up, right, down, left.
constexpr uint32_t kNumber[16] = {0, 0, 0x400, 0x800, 0x20, 0x8, 0x4, 0x10, 0x2, 0x1000, 0x2000, 0x1, 0x40, 0x200, 0x80, 0x100};
template <class T> T at(const uint8_t* p, size_t off) { T v; memcpy(&v, p + off, sizeof v); return v; }
template <class T> void put(uint8_t* p, size_t off, T v) { memcpy(p + off, &v, sizeof v); }
}  // namespace
bool padObject(const uint8_t* pad, State* out) {
    *out = {};
    if (pad[0x45C] != 1) return false;
    const uint32_t down = at<uint32_t>(pad, 0x30);
    for (int n = 2; n < 16; ++n)
        if (down >> n & 1) out->buttons |= kNumber[n];
    out->lx = at<float>(pad, 0x38);
    out->ly = at<float>(pad, 0x3C);
    out->rx = at<float>(pad, 0x40);
    out->ry = at<float>(pad, 0x44);
    out->lt = at<float>(pad, 0x48);
    out->rt = at<float>(pad, 0x4C);
    return true;
}
void filterObject(uint8_t* pad, uint32_t keep, bool still) {
    if (pad[0x45C] != 1) return;
    const uint32_t was = at<uint32_t>(pad, 0x30);
    uint32_t is = was;
    for (int n = 2; n < 16; ++n)
        if ((was >> n & 1) && !(kNumber[n] & keep)) {
            is &= ~(1u << n);
            put(pad, 0x48 + size_t(n) * 4, 0.f);
        }
    if (is != was) {
        put(pad, 0x30, is);
        put(pad, 0x4A8, is);
    }
    if (still)
        for (const size_t off : {0x38, 0x3C, 0x40, 0x44, 0x48, 0x4C}) put(pad, off, 0.f);
}
uint32_t fromXInput(uint32_t x) {
    uint32_t gi = 0;
    for (const Pair& p : kMap)
        if (x & p.x) gi |= p.gi;
    return gi;
}
}  // namespace gistub
