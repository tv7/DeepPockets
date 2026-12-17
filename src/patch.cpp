#include "patch.h"

#include <windows.h>

#include "main.h"

namespace patch {
uint64_t base() { return reinterpret_cast<uint64_t>(getGameBase()); }
uint8_t* reach(size_t size) {
    const uint64_t b = base();
    for (uint64_t a = (b & ~0xFFFFull) - 0x10000; a > b - 0x70000000ull && a > 0x10000; a -= 0x10000)
        if (void* p = VirtualAlloc(reinterpret_cast<void*>(a), size, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) return static_cast<uint8_t*>(p);
    return nullptr;
}
bool write4(uint64_t at, int32_t v) {
    DWORD old = 0, t = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(at), 4, PAGE_EXECUTE_READWRITE, &old)) return false;
    InterlockedExchange(reinterpret_cast<volatile LONG*>(at), v);
    VirtualProtect(reinterpret_cast<void*>(at), 4, old, &t);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(at), 4);
    return true;
}
}  // namespace patch
